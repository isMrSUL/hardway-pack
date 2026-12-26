#include "blood_pass.h"
#include "drops.h"
#include "gpu.h"
#include "gravity.h"
#include "hooks.h"
#include "log.h"
#include "menu.h"
#include "scene_depth.h"
#include "settings.h"
#include "shaders.h"
#include "viewer.h"
#include "watcher.h"
#include <map>

static void(STDMETHODCALLTYPE* Orig_ExecuteCommandLists)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);
static HRESULT(STDMETHODCALLTYPE* Orig_Reset)(ID3D12GraphicsCommandList*, ID3D12CommandAllocator*, ID3D12PipelineState*);
static void(STDMETHODCALLTYPE* Orig_ResourceBarrier)(ID3D12GraphicsCommandList*, UINT, const D3D12_RESOURCE_BARRIER*);
static HRESULT(STDMETHODCALLTYPE* Orig_Present)(IDXGISwapChain*, UINT, UINT);
static HRESULT(STDMETHODCALLTYPE* Orig_Present1)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);

static const auto kReadByPixel = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
static const auto kReadByCompute = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
static const auto kReadByBoth = (D3D12_RESOURCE_STATES)(kReadByPixel | kReadByCompute);
static const auto kWrite = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
static const auto kDraw = D3D12_RESOURCE_STATE_RENDER_TARGET;

// ==================================================================================== the blood we look after

// What the mod knows about one blood texture beyond the picture itself.
// Two textures of a kind: every tick reads the one from last time and writes the other.
struct Blood
{
    D3D12_RESOURCE_STATES state;        // what the game last used its texture for
    int match;
    ID3D12Resource* wounds[2];          // .x how much blood, .y how fresh, .z open cut, ... (see psA)
    ID3D12Resource* drips[2];           // see psF
    int current;                        // which of the two is the newest
    bool ready;
    int mapSlot;                        // gravity and position map, 0 = none
    ID3D12Resource *height, *curve, *flow, *stain;     // the liquid film (see film.hlsl); null = no film
};

static CRITICAL_SECTION g_lock;
static std::map<ID3D12Resource*, Blood> g_bloods;
static std::map<ID3D12CommandList*, std::map<ID3D12Resource*, D3D12_RESOURCE_STATES>> g_statesInLists;
static ID3D12CommandQueue* g_queue;

static volatile long g_barriersSeen, g_errors;
static long g_passes, g_texturesDone, g_skipped, g_released;

CRITICAL_SECTION& PassLock() { return g_lock; }
ID3D12CommandQueue* GameQueue() { return g_queue; }
long CountPassError() { return CountUp(g_errors); }
void ExecuteUnhooked(ID3D12CommandQueue* queue, UINT count, ID3D12CommandList* const* lists) { Orig_ExecuteCommandLists(queue, count, lists); }

// ================================================================================================== set-up

static const int kFrames = 4;               // how many of our command lists may be waiting for the GPU
static const int kMaxTextures = 32;         // per tick
static const int kViewsPerTexture = 24;     // 16 for the drawing passes + 8 for the film
static const int kTargetsPerTexture = 4;

enum FilmStep { kLap, kFlux, kUpdate, kNeck, kBleed, kStainDry, kSeam, kFilmSteps };

static bool g_setupFailed;
static ID3D12RootSignature *g_drawRoot, *g_filmRoot;
static ID3D12PipelineState *g_agePipeline, *g_dripPipeline, *g_packPipeline;
static ID3D12PipelineState *g_filmHalf[kFilmSteps], *g_filmFull[kFilmSteps];
static ID3D12DescriptorHeap *g_targetHeap, *g_viewHeap;
static ID3D12CommandAllocator* g_allocators[kFrames];
static ID3D12GraphicsCommandList* g_list;
static ID3D12Fence* g_fence;
static UINT64 g_fenceValues[kFrames], g_nextFence = 1;
static int g_frame;

bool IsOurCommandList(const ID3D12CommandList* list)
{
    return list && (list == g_list || IsDropsList(list) || IsMenuList(list));
}

static ID3D12PipelineState* MakeFullscreenPipeline(ID3D12Device* device, D3D12_SHADER_BYTECODE pixel, DXGI_FORMAT target, UINT8 channels)
{
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = DrawPipelineDesc(g_drawRoot, SHADER(blood_pass_vs), pixel, target);
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = channels;
    d.RasterizerState.DepthClipEnable = TRUE;
    ID3D12PipelineState* pipeline = nullptr;
    const HRESULT hr = device->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&pipeline));
    if (FAILED(hr))
        Log("B3: pipeline refused 0x%08lX", hr);
    return pipeline;
}

static void InitFilm(ID3D12Device* device)
{
    const D3D12_DESCRIPTOR_RANGE ranges[] = {
        { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 5, 0, 0, 0 },
        { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 3, 0, 0, 5 },
    };
    const D3D12_ROOT_PARAMETER parameters[] = { RootConstants(12), RootTable(ranges, 2) };
    HRESULT hr = CreateRootSignature(device, parameters, 2, &g_filmRoot);

    // Same order as FilmStep. The body's film has half the resolution of its blood texture, the head's has all of it.
    const D3D12_SHADER_BYTECODE half[kFilmSteps] = { SHADER(film_half_csLap), SHADER(film_half_csFlux), SHADER(film_half_csUpdate),
        SHADER(film_half_csNeck), SHADER(film_half_csBleed), SHADER(film_half_csStainDry), SHADER(film_half_csSeam) };
    const D3D12_SHADER_BYTECODE full[kFilmSteps] = { SHADER(film_full_csLap), SHADER(film_full_csFlux), SHADER(film_full_csUpdate),
        SHADER(film_full_csNeck), SHADER(film_full_csBleed), SHADER(film_full_csStainDry), SHADER(film_full_csSeam) };
    for (int i = 0; i < kFilmSteps && SUCCEEDED(hr); ++i)
        hr = CreateComputePipeline(device, g_filmRoot, half[i], &g_filmHalf[i]);
    for (int i = 0; i < kFilmSteps && SUCCEEDED(hr); ++i)
        hr = CreateComputePipeline(device, g_filmRoot, full[i], &g_filmFull[i]);
    if (FAILED(hr))
    {
        Log("FILM: pipelines refused 0x%08lX - film off (drips stay)", hr);
        g_settings.film = 0;
        return;
    }
    Log("FILM: thin-film blood ON (%d steps per tick, half-resolution film)", g_settings.filmSteps);
}

static bool InitBloodPass(ID3D12Device* device)
{
    if (g_list && g_fence)
        return true;
    if (g_setupFailed)
        return false;
    g_setupFailed = true;                       // until everything below has worked
    UseGameDevice(device);

    const D3D12_DESCRIPTOR_RANGE textures = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 4, 0, 0, 0 };
    const D3D12_ROOT_PARAMETER parameters[] = { RootConstants(7, D3D12_SHADER_VISIBILITY_PIXEL), RootTable(&textures, 1, D3D12_SHADER_VISIBILITY_PIXEL) };
    const HRESULT hr = CreateRootSignature(device, parameters, 2, &g_drawRoot);
    if (FAILED(hr))
    {
        Log("B3: root signature refused 0x%08lX - pass off", hr);
        return false;
    }

    OurOwnCalls guard;
    // The last pipeline draws into the game's own texture. It must not touch alpha: the game uses it.
    g_agePipeline = MakeFullscreenPipeline(device, SHADER(blood_pass_psA), DXGI_FORMAT_R16G16B16A16_FLOAT, D3D12_COLOR_WRITE_ENABLE_ALL);
    g_packPipeline = MakeFullscreenPipeline(device, SHADER(blood_pass_psB), DXGI_FORMAT_R8G8B8A8_UNORM,
        D3D12_COLOR_WRITE_ENABLE_RED | D3D12_COLOR_WRITE_ENABLE_GREEN | D3D12_COLOR_WRITE_ENABLE_BLUE);
    g_dripPipeline = MakeFullscreenPipeline(device, SHADER(blood_pass_psF), DXGI_FORMAT_R16G16B16A16_FLOAT, D3D12_COLOR_WRITE_ENABLE_ALL);
    if (!g_agePipeline || !g_packPipeline || !g_dripPipeline)
        return false;

    const D3D12_DESCRIPTOR_HEAP_DESC targets = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, kFrames * kMaxTextures * kTargetsPerTexture, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    const D3D12_DESCRIPTOR_HEAP_DESC views = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kFrames * kMaxTextures * kViewsPerTexture, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    if (FAILED(device->CreateDescriptorHeap(&targets, IID_PPV_ARGS(&g_targetHeap))) || FAILED(device->CreateDescriptorHeap(&views, IID_PPV_ARGS(&g_viewHeap))))
        return false;
    for (auto& allocator : g_allocators)
        if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))))
            return false;
    if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocators[0], nullptr, IID_PPV_ARGS(&g_list))))
        return false;
    g_list->Close();
    if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence))))
        return false;

    if (g_settings.film)
        InitFilm(device);
    g_setupFailed = false;
    Log("B3: real-age + flow pass ready (3 pipelines, %d allocators, tick %d ms, dries over %d s, flow %s, head dir %d, body dir %d, speed %d%%)",
        kFrames, g_settings.tickMs, g_settings.drySeconds, g_settings.flow ? "ON" : "off", g_settings.headFlowDir, g_settings.bodyFlowDir, g_settings.flowSpeedPercent);
    return true;
}

// ================================================================================= textures for one Blood

static bool MakeBloodTextures(Blood& b, const D3D12_RESOURCE_DESC& map)
{
    ID3D12Device* device = GameDevice();
    const DXGI_FORMAT format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    const D3D12_CLEAR_VALUE black = { format };
    const D3D12_RESOURCE_DESC state = TextureDesc(format, map.Width, map.Height, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    for (ID3D12Resource** texture : { &b.wounds[0], &b.wounds[1], &b.drips[0], &b.drips[1] })
        if (!*texture && !(*texture = CreateResource(device, D3D12_HEAP_TYPE_DEFAULT, state, kDraw, &black)))
            return false;

    b.height = b.curve = b.flow = b.stain = nullptr;
    if (!g_settings.film || !g_filmRoot)
        return true;
    const UINT shrink = map.Width == map.Height ? 1 : 2;    // head: full size, body: half
    const struct { ID3D12Resource** texture; DXGI_FORMAT format; } film[] = {
        { &b.height, DXGI_FORMAT_R32_FLOAT }, { &b.curve, DXGI_FORMAT_R32_FLOAT },
        { &b.flow, DXGI_FORMAT_R32G32_FLOAT }, { &b.stain, DXGI_FORMAT_R16G16_FLOAT },
    };
    for (const auto& f : film)
    {
        const D3D12_RESOURCE_DESC d = TextureDesc(f.format, map.Width / shrink, map.Height / shrink, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
        *f.texture = CreateResource(device, D3D12_HEAP_TYPE_DEFAULT, d, kWrite, nullptr);
        if (!*f.texture)
        {
            Log("FILM: could not make the film textures - film off for this one");
            SafeRelease(b.height);
            SafeRelease(b.curve);
            SafeRelease(b.flow);
            break;
        }
    }
    return true;
}

// A new match has new blood textures. Give back everything that belonged to older ones.
static void ReleaseOldMatches()
{
    const int match = CurrentMatch();
    bool any = false;
    for (const auto& entry : g_bloods)
        any |= entry.second.match < match;
    if (!any)
        return;

    // The GPU may still be working with them.
    if (g_fence && g_nextFence > 1 && g_fence->GetCompletedValue() < g_nextFence - 1)
    {
        HANDLE done = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        g_fence->SetEventOnCompletion(g_nextFence - 1, done);
        WaitForSingleObject(done, 1000);
        CloseHandle(done);
    }
    for (auto it = g_bloods.begin(); it != g_bloods.end();)
    {
        Blood& b = it->second;
        if (b.match >= match)
        {
            ++it;
            continue;
        }
        for (ID3D12Resource** texture : { &b.wounds[0], &b.wounds[1], &b.drips[0], &b.drips[1], &b.height, &b.curve, &b.flow, &b.stain })
            SafeRelease(*texture);
        FreeMapSlot(b.mapSlot);
        NewMatch();
        it->first->Release();
        ++g_released;
        it = g_bloods.erase(it);
    }
}

// ======================================================================================== one tick's work

// Same order as `cbuffer C` in blood_pass.hlsl.
struct PassConstants
{
    float seconds, dryRate, direction, tick, flow, speed, mapSlot;
};
// Same order as `cbuffer C` in film.hlsl.
struct FilmConstants
{
    UINT width, height;
    float step, tension, spread, gravity, wetLayer, most, feed;
    int texelsPerMapTexel;
    float downX, downY;
};
static_assert(sizeof(PassConstants) == 7 * 4 && sizeof(FilmConstants) == 12 * 4, "must match the shaders");

// Everything the steps below need to know about the texture they are working on.
struct Work
{
    ID3D12Resource* map;                // the game's blood texture
    D3D12_RESOURCE_DESC desc;
    Blood* blood;
    bool head;
    ID3D12Resource *oldWounds, *newWounds, *oldDrips, *newDrips;
    ID3D12Resource *gravity, *position; // null = not known
    bool film;
    PassConstants constants;
    D3D12_CPU_DESCRIPTOR_HANDLE targets, views;
    D3D12_GPU_DESCRIPTOR_HANDLE viewsGpu;

    D3D12_CPU_DESCRIPTOR_HANDLE Target(int i) const { return Offset(targets, i, TargetStep()); }
    D3D12_CPU_DESCRIPTOR_HANDLE View(int i) const { return Offset(views, i, DescriptorStep()); }
    D3D12_GPU_DESCRIPTOR_HANDLE Table(int i) const { return Offset(viewsGpu, i, DescriptorStep()); }
};
enum { kTargetWounds, kTargetDrips, kTargetMap, kTargetSpare };
enum { kTableAge = 0, kTableDrips = 4, kTablePack = 8, kTableDrops = 12, kTableFilm = 16 };

static double g_tick;                   // counts up by one every tick; the shaders use it for randomness

static void BindDrawing(const Work& w)
{
    g_list->SetGraphicsRootSignature(g_drawRoot);
    g_list->SetGraphicsRoot32BitConstants(0, 7, &w.constants, 0);
}

static void DrawFullscreen(ID3D12PipelineState* pipeline, D3D12_GPU_DESCRIPTOR_HANDLE table, D3D12_CPU_DESCRIPTOR_HANDLE target)
{
    g_list->SetPipelineState(pipeline);
    g_list->SetGraphicsRootDescriptorTable(1, table);
    g_list->OMSetRenderTargets(1, &target, FALSE, nullptr);
    g_list->DrawInstanced(3, 1, 0, 0);
}

static void ClearNewTextures(const Work& w)
{
    const float black[4] = {};
    for (ID3D12Resource* texture : { w.blood->wounds[0], w.blood->wounds[1], w.blood->drips[0], w.blood->drips[1] })
    {
        GameDevice()->CreateRenderTargetView(texture, nullptr, w.Target(0));
        g_list->ClearRenderTargetView(w.Target(0), black, 0, nullptr);
        Transition(g_list, texture, kDraw, kReadByPixel);
    }
}

static void ClearMap(const Work& w, ID3D12Resource* map, DXGI_FORMAT format)
{
    const float black[4] = {};
    const D3D12_RENDER_TARGET_VIEW_DESC view = TextureRtv(format);
    GameDevice()->CreateRenderTargetView(map, &view, w.Target(kTargetSpare));
    Transition(g_list, map, kWrite, kDraw);
    g_list->ClearRenderTargetView(w.Target(kTargetSpare), black, 0, nullptr);
    Transition(g_list, map, kDraw, kWrite);
}

static void MakeViews(const Work& w)
{
    ID3D12Device* device = GameDevice();
    const DXGI_FORMAT half4 = DXGI_FORMAT_R16G16B16A16_FLOAT;
    const struct { ID3D12Resource* texture; DXGI_FORMAT format; } views[] = {
        // step 1, psA: the game's blood map, our state from last time, gravity
        { w.map, DXGI_FORMAT_R8G8B8A8_UNORM }, { w.oldWounds, half4 }, { w.oldWounds, half4 }, { w.gravity, half4 },
        // step 2, psF: the new state and the old drips
        { w.map, DXGI_FORMAT_R8G8B8A8_UNORM }, { w.newWounds, half4 }, { w.oldDrips, half4 }, { w.gravity, half4 },
        // step 5, psB: everything together, back into the game's blood map
        { w.film ? w.blood->stain : w.newWounds, w.film ? DXGI_FORMAT_R16G16_FLOAT : half4 }, { w.newWounds, half4 }, { w.newDrips, half4 }, { w.gravity, half4 },
        // step 3, falling drops
        { w.newDrips, half4 }, { w.position, DXGI_FORMAT_R32G32B32A32_FLOAT }, { w.newWounds, half4 }, { w.gravity, half4 },
    };
    for (int i = 0; i < (int)_countof(views); ++i)
    {
        const D3D12_SHADER_RESOURCE_VIEW_DESC d = TextureSrv(views[i].format);
        device->CreateShaderResourceView(views[i].texture, &d, w.View(i));
    }
    const D3D12_RENDER_TARGET_VIEW_DESC mapView = TextureRtv(DXGI_FORMAT_R8G8B8A8_UNORM);
    device->CreateRenderTargetView(w.newWounds, nullptr, w.Target(kTargetWounds));
    device->CreateRenderTargetView(w.newDrips, nullptr, w.Target(kTargetDrips));
    device->CreateRenderTargetView(w.map, &mapView, w.Target(kTargetMap));
}

static void MakeFilmViews(const Work& w)
{
    ID3D12Device* device = GameDevice();
    int at = kTableFilm;
    const auto writable = [&](ID3D12Resource* texture, DXGI_FORMAT format)
    {
        const D3D12_UNORDERED_ACCESS_VIEW_DESC d = TextureUav(format);
        device->CreateUnorderedAccessView(texture, nullptr, &d, w.View(at++));
    };
    const auto readable = [&](ID3D12Resource* texture, DXGI_FORMAT format)
    {
        const D3D12_SHADER_RESOURCE_VIEW_DESC d = TextureSrv(format);
        device->CreateShaderResourceView(texture, &d, w.View(at++));
    };
    writable(w.blood->height, DXGI_FORMAT_R32_FLOAT);
    writable(w.blood->curve, DXGI_FORMAT_R32_FLOAT);
    writable(w.blood->flow, DXGI_FORMAT_R32G32_FLOAT);
    const D3D12_UNORDERED_ACCESS_VIEW_DESC raw = RawBufferUav(kGearHashBytes / 4);
    device->CreateUnorderedAccessView(GearHash(), nullptr, &raw, w.View(at++));
    writable(w.blood->stain, DXGI_FORMAT_R16G16_FLOAT);
    readable(w.gravity, DXGI_FORMAT_R16G16B16A16_FLOAT);
    readable(w.newWounds, DXGI_FORMAT_R16G16B16A16_FLOAT);
    readable(w.position, DXGI_FORMAT_R32G32B32A32_FLOAT);
}

// The liquid film: thin streams that run down from the cuts and leave stains. See film.hlsl.
static void RunFilm(const Work& w)
{
    MakeFilmViews(w);
    ID3D12PipelineState* const* steps = w.head ? g_filmFull : g_filmHalf;
    const int shrink = w.head ? 1 : 2;
    const int sharpness = w.desc.Width / (w.head ? 512 : 1024) > 1 ? (int)(w.desc.Width / (w.head ? 512 : 1024)) : 1;

    FilmConstants c = {};
    c.width = (UINT)w.desc.Width / shrink;
    c.height = w.desc.Height / shrink;
    c.step = 2.0f;
    c.tension = 0.0015f;
    c.spread = 0.03f;
    c.gravity = 0.6f;
    c.wetLayer = 0.003f;
    c.most = 3.0f;
    c.feed = 0.3f;
    c.texelsPerMapTexel = w.gravity ? 4 / shrink * sharpness : 0;
    c.downY = (w.head ? g_settings.headFlowDir : g_settings.bodyFlowDir) < 0 ? -1.0f : 1.0f;

    Transition(g_list, w.newWounds, kReadByPixel, kReadByBoth);
    if (w.gravity)
        Transition(g_list, w.gravity, kWrite, kReadByCompute);
    g_list->SetComputeRootSignature(g_filmRoot);
    g_list->SetComputeRoot32BitConstants(0, 12, &c, 0);
    g_list->SetComputeRootDescriptorTable(1, w.Table(kTableFilm));

    const auto run = [&](FilmStep step)
    {
        g_list->SetPipelineState(steps[step]);
        g_list->Dispatch((c.width + 7) / 8, (c.height + 7) / 8, 1);
        WaitForWrites(g_list, nullptr);
    };
    run(kStainDry);
    if (GearHash() && g_settings.rebleed)
        run(kBleed);
    if (GearHash() && w.position)
    {
        // The texture is cut up into pieces; position lets blood cross from one piece to the next.
        Transition(g_list, w.position, kWrite, kReadByCompute);
        run(kSeam);
        run(kNeck);
        Transition(g_list, w.position, kReadByCompute, kWrite);
    }
    const int rounds = w.head ? g_settings.filmSteps : g_settings.filmSteps * 2;
    for (int i = 0; i < rounds; ++i)
    {
        run(kLap);
        run(kFlux);
        run(kUpdate);
    }

    if (w.gravity)
        Transition(g_list, w.gravity, kReadByCompute, kWrite);
    Transition(g_list, w.newWounds, kReadByBoth, kReadByPixel);
}

// Everything that happens to one blood texture in one tick. Returns false if it had to be skipped.
static bool UpdateBlood(ID3D12Resource* map, Blood& blood, int frame, int index, float seconds, bool gravityReady, bool takePicture)
{
    Work w = {};
    w.map = map;
    w.blood = &blood;
    w.desc = map->GetDesc();
    w.head = w.desc.Width == w.desc.Height;
    const int slot = frame * kMaxTextures + index;
    w.targets = Offset(g_targetHeap->GetCPUDescriptorHandleForHeapStart(), slot * kTargetsPerTexture, TargetStep());
    w.views = Offset(g_viewHeap->GetCPUDescriptorHandleForHeapStart(), slot * kViewsPerTexture, DescriptorStep());
    w.viewsGpu = Offset(g_viewHeap->GetGPUDescriptorHandleForHeapStart(), slot * kViewsPerTexture, DescriptorStep());

    if (!blood.ready)
    {
        if (!MakeBloodTextures(blood, w.desc))
        {
            if (CountPassError() <= 5)
                Log("B3: could not make a state texture");
            return false;
        }
        ClearNewTextures(w);
        blood.current = 0;
        blood.ready = true;
    }
    w.oldWounds = blood.wounds[blood.current];
    w.newWounds = blood.wounds[1 - blood.current];
    w.oldDrips = blood.drips[blood.current];
    w.newDrips = blood.drips[1 - blood.current];
    w.film = g_settings.film && blood.height;

    if (gravityReady && !blood.mapSlot)
        blood.mapSlot = ClaimMapSlot();
    if (blood.mapSlot)
    {
        w.gravity = GravityMap(blood.mapSlot);
        w.position = PositionMap(blood.mapSlot);
        if (w.gravity && TakeNeedsClearing(blood.mapSlot))
            ClearMap(w, w.gravity, DXGI_FORMAT_R16G16B16A16_FLOAT);
    }
    const bool mapsUsable = w.gravity && MapsHaveSettled();

    w.constants.seconds = seconds;
    w.constants.dryRate = 1.0f / (g_settings.drySeconds > 0 ? g_settings.drySeconds : 1);
    w.constants.direction = (float)(w.head ? g_settings.headFlowDir : g_settings.bodyFlowDir);
    w.constants.tick = (float)g_tick;
    w.constants.flow = w.film ? (w.head ? 3.0f : 2.0f) : (float)g_settings.flow;
    w.constants.speed = g_settings.flowSpeedPercent / 100.0f;
    w.constants.mapSlot = mapsUsable ? (float)blood.mapSlot : -1.0f;       // the shaders find their maps with it

    MakeViews(w);
    BindDrawing(w);
    const D3D12_VIEWPORT viewport = { 0, 0, (float)w.desc.Width, (float)w.desc.Height, 0, 1 };
    const D3D12_RECT scissor = { 0, 0, (LONG)w.desc.Width, (LONG)w.desc.Height };
    g_list->RSSetViewports(1, &viewport);
    g_list->RSSetScissorRects(1, &scissor);

    const D3D12_RESOURCE_STATES gameState = blood.state;
    const D3D12_RESOURCE_STATES readState = (gameState & kReadByPixel) ? gameState : kReadByPixel;
    Transition(g_list, map, gameState, readState);

    // 1. What did the game paint since last time? Age what was there, find new cuts.
    Transition(g_list, w.newWounds, kReadByPixel, kDraw);
    DrawFullscreen(g_agePipeline, w.Table(kTableAge), w.Target(kTargetWounds));
    Transition(g_list, w.newWounds, kDraw, kReadByPixel);

    // 2. Drips run down from wet blood.
    if (w.gravity)
        Transition(g_list, w.gravity, kWrite, kReadByPixel);
    Transition(g_list, w.newDrips, kReadByPixel, kDraw);
    DrawFullscreen(g_dripPipeline, w.Table(kTableDrips), w.Target(kTargetDrips));
    Transition(g_list, w.newDrips, kDraw, kReadByPixel);
    if (w.gravity)
        Transition(g_list, w.gravity, kReadByPixel, kWrite);

    // 3. Some drips let go of the skin.
    if (w.position && mapsUsable && InitDrops())
    {
        SpawnDrops(g_list, { w.Table(kTableDrops), w.newDrips, w.position, w.newWounds, w.gravity, (UINT)w.desc.Width, w.desc.Height, seconds, (UINT)g_tick });
        ClearMap(w, w.position, DXGI_FORMAT_R32G32B32A32_FLOAT);     // the wrestler moves; old places are worthless
        BindDrawing(w);
    }

    // 4. The liquid film.
    if (w.film)
    {
        RunFilm(w);
        Transition(g_list, blood.stain, kWrite, kReadByPixel);
        BindDrawing(w);
    }

    // 5. Pack the result into the game's own texture. From here on the game draws the wrestler with it.
    Transition(g_list, map, readState, kDraw);
    DrawFullscreen(g_packPipeline, w.Table(kTablePack), w.Target(kTargetMap));
    if (w.film)
        Transition(g_list, blood.stain, kReadByPixel, kWrite);

    D3D12_RESOURCE_STATES endState = kDraw;
    if (takePicture)
        endState = RecordPicture(g_list, frame, index, map, w.desc);
    Transition(g_list, map, endState, gameState);       // exactly as the game left it

    blood.current = 1 - blood.current;
    return true;
}

static void RunBloodPass(ID3D12CommandQueue* queue)
{
    static LARGE_INTEGER s_lastTick;
    LARGE_INTEGER now, perSecond;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&perSecond);
    if (s_lastTick.QuadPart && (now.QuadPart - s_lastTick.QuadPart) * 1000 < g_settings.tickMs * perSecond.QuadPart)
        return;

    ID3D12Device* device = nullptr;
    if (FAILED(queue->GetDevice(IID_PPV_ARGS(&device))) || !device)
        return;
    const bool ready = InitBloodPass(device);
    device->Release();
    if (!ready)
        return;

    ReleaseOldMatches();
    if (g_bloods.empty())
        return;
    const bool gravityReady = InitGravity();

    const int frame = g_frame;
    if (g_fence->GetCompletedValue() < g_fenceValues[frame])
    {
        ++g_skipped;                                    // the GPU is behind; never wait for it
        return;
    }
    g_frame = (frame + 1) % kFrames;
    float seconds = s_lastTick.QuadPart ? (float)(now.QuadPart - s_lastTick.QuadPart) / (float)perSecond.QuadPart : 0.0f;
    if (seconds > 1.0f)
        seconds = 1.0f;
    s_lastTick = now;
    SavePictures(frame);
    const bool takePictures = StartPictures(now, perSecond);

    int done = 0;
    HRESULT hr;
    {
        OurOwnCalls guard;
        g_allocators[frame]->Reset();
        g_list->Reset(g_allocators[frame], g_agePipeline);
        g_list->SetDescriptorHeaps(1, &g_viewHeap);
        g_list->SetGraphicsRootSignature(g_drawRoot);
        g_list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_tick += 1.0;
        if (gravityReady)
            TickGearHash(g_list);
        if (DropsReady())
            ResetDropCounter(g_list);
        for (auto& entry : g_bloods)
        {
            if (done == kMaxTextures)
                break;
            if (IsWrestlerBlood(entry.first) && UpdateBlood(entry.first, entry.second, frame, done, seconds, gravityReady, takePictures))
                ++done;
        }
        hr = g_list->Close();
    }
    if (FAILED(hr))
    {
        if (CountPassError() <= 5)
            Log("B3: closing our list failed 0x%08lX", hr);
        return;
    }
    Submit(queue, g_list, g_fence, g_fenceValues[frame], g_nextFence);
    g_texturesDone += done;
    if (g_passes++ == 0)
        Log("B3: FIRST real-age pass submitted over %d blood texture(s)", done);
}

// =================================================================================================== hooks

// Direct3D 12 makes every program keep track of what a texture is being used for ("resource state"), and
// changes it with barriers in command lists. To slip our work in between, we must know the state the game
// left its blood textures in. So: note the barriers per list, and take them over when a list is executed.

static void STDMETHODCALLTYPE Hook_ResourceBarrier(ID3D12GraphicsCommandList* list, UINT count, const D3D12_RESOURCE_BARRIER* barriers)
{
    Orig_ResourceBarrier(list, count, barriers);
    if (OurOwnCalls::Active() || !barriers)
        return;
    for (UINT i = 0; i < count; ++i)
    {
        if (barriers[i].Type != D3D12_RESOURCE_BARRIER_TYPE_TRANSITION)
            continue;
        const D3D12_RESOURCE_TRANSITION_BARRIER& t = barriers[i].Transition;
        if (t.Subresource != 0 && t.Subresource != D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES)
            continue;
        if (!t.pResource || (t.pResource != MainDepth() && !IsWrestlerBlood(t.pResource)))
            continue;
        CountUp(g_barriersSeen);
        ScopedLock lock(g_lock);
        g_statesInLists[list][t.pResource] = t.StateAfter;
    }
}

static HRESULT STDMETHODCALLTYPE Hook_Reset(ID3D12GraphicsCommandList* list, ID3D12CommandAllocator* allocator, ID3D12PipelineState* pipeline)
{
    if (!OurOwnCalls::Active())
    {
        ScopedLock lock(g_lock);
        g_statesInLists.erase(list);
    }
    return Orig_Reset(list, allocator, pipeline);
}

static void TakeOverStates(ID3D12CommandList* list)
{
    const auto noted = g_statesInLists.find(list);
    if (noted == g_statesInLists.end())
        return;
    for (const auto& [resource, state] : noted->second)
    {
        if (resource == MainDepth())
        {
            NoteMainDepthState(state);
            continue;
        }
        const auto known = g_bloods.find(resource);
        if (known != g_bloods.end())
        {
            known->second.state = state;
        }
        else if (IsWrestlerBlood(resource))
        {
            resource->AddRef();
            Blood b = {};
            b.state = state;
            b.match = MatchOf(resource);
            g_bloods[resource] = b;
        }
    }
    g_statesInLists.erase(noted);
}

static void STDMETHODCALLTYPE Hook_ExecuteCommandLists(ID3D12CommandQueue* queue, UINT count, ID3D12CommandList* const* lists)
{
    Orig_ExecuteCommandLists(queue, count, lists);
    if (OurOwnCalls::Active() || !g_settings.passEnabled || !lists || g_setupFailed)
        return;

    ScopedLock lock(g_lock);
    for (UINT i = 0; i < count; ++i)
        TakeOverStates(lists[i]);

    if (queue->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT)
        return;                                         // copy and compute queues cannot draw

    if (DropsReady() && MainDepth())
    {
        bool drewMainView = false;
        for (UINT i = 0; i < count; ++i)
            drewMainView |= lists[i] && DrewTheMainView(lists[i]);
        if (drewMainView)
            CopySceneDepth(queue);
    }
    g_queue = queue;
    if (!g_bloods.empty())
        RunBloodPass(queue);
}

static void BeforePresent(IDXGISwapChain* swapChain, UINT flags)
{
    if (flags & DXGI_PRESENT_TEST)
        return;
    DrawFallingDrops(swapChain);
    if (!OurOwnCalls::Active() && GameDevice() && g_queue)
    {
        OurOwnCalls guard;
        DrawMenuOver(swapChain, GameDevice(), g_queue);
    }
}

static HRESULT STDMETHODCALLTYPE Hook_Present(IDXGISwapChain* swapChain, UINT sync, UINT flags)
{
    BeforePresent(swapChain, flags);
    return Orig_Present(swapChain, sync, flags);
}

static HRESULT STDMETHODCALLTYPE Hook_Present1(IDXGISwapChain1* swapChain, UINT sync, UINT flags, const DXGI_PRESENT_PARAMETERS* parameters)
{
    BeforePresent(swapChain, flags);
    return Orig_Present1(swapChain, sync, flags, parameters);
}

// Present belongs to the swap chain, and a swap chain needs a window: make a tiny hidden one.
static void InstallPresentHooks(ID3D12CommandQueue* queue)
{
    IDXGIFactory2* factory = nullptr;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) || !factory)
    {
        Log("B6: no DXGI factory - drops off");
        return;
    }
    HWND window = CreateWindowExA(0, "STATIC", "hardway-hidden", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, nullptr, nullptr);
    DXGI_SWAP_CHAIN_DESC1 d = {};
    d.Width = 16;
    d.Height = 16;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount = 2;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* chain = nullptr;
    const HRESULT hr = window ? factory->CreateSwapChainForHwnd(queue, window, &d, nullptr, nullptr, &chain) : E_FAIL;
    if (SUCCEEDED(hr) && chain)
    {
        Hook(chain, SwapChainSlot::Present, Hook_Present, &Orig_Present, "IDXGISwapChain::Present");
        Hook(chain, SwapChainSlot::Present1, Hook_Present1, &Orig_Present1, "IDXGISwapChain1::Present1");
        chain->Release();
    }
    else
    {
        Log("B6: hidden swap chain refused 0x%08lX - drops off", hr);
    }
    if (window)
        DestroyWindow(window);
    factory->Release();
}

void InstallPassHooks(ID3D12Device* device)
{
    InitializeCriticalSection(&g_lock);

    ID3D12CommandQueue* queue = nullptr;
    const D3D12_COMMAND_QUEUE_DESC queueDesc = { D3D12_COMMAND_LIST_TYPE_DIRECT };
    if (SUCCEEDED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue))))
    {
        Hook(queue, QueueSlot::ExecuteCommandLists, Hook_ExecuteCommandLists, &Orig_ExecuteCommandLists, "ExecuteCommandLists");
        InstallPresentHooks(queue);
        queue->Release();
    }

    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    if (SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))
        && SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_PPV_ARGS(&list))))
    {
        Hook(list, ListSlot::Reset, Hook_Reset, &Orig_Reset, "CommandList::Reset");
        Hook(list, ListSlot::ResourceBarrier, Hook_ResourceBarrier, &Orig_ResourceBarrier, "ResourceBarrier");
        list->Close();
    }
    SafeRelease(list);
    SafeRelease(allocator);

    StartViewerHotkey();
    Log("B3: real-age pass is %s (hardway.ini [Pass] Enabled); F4 = menu, F6 = blood viewer recording", g_settings.passEnabled ? "ON" : "OFF");
}

void ReportPass()
{
    Log("B3: %ld barrier(s) on blood textures seen; %zu texture(s) tracked; our pass ran %ld time(s) over %ld texture(s); %ld skipped (GPU busy); %ld released; %ld error(s); viewer saved %ld picture(s)%s",
        g_barriersSeen, g_bloods.size(), g_passes, g_texturesDone, g_skipped, g_released, g_errors, PicturesSaved(),
        g_setupFailed ? "; PASS DISABLED after a setup failure" : "");
    ReportGravity();
    ReportDrops();
}
