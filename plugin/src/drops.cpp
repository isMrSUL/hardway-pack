#include "drops.h"
#include "blood_pass.h"
#include "gpu.h"
#include "gravity.h"
#include "hooks.h"
#include "log.h"
#include "scene_depth.h"
#include "settings.h"
#include "shaders.h"
#include <map>

static const UINT kMaxDrops = 256;
static const UINT kDropBytes = 32;              // see `struct Drop` in drops.hlsl
static const UINT kGroupSize = 64;              // csUpdate handles 64 drops per group
static const int kFrames = 3;

// Same order as `cbuffer D` in drops.hlsl.
struct DropConstants
{
    float seconds, gravity, radius;
    UINT maxDrops;
    UINT a, b;                                  // spawn: texture size.   draw: a = test against the scene depth
    union { float screenWidth; UINT tick; };
    float screenHeight;
};
static_assert(sizeof(DropConstants) == 32, "must match drops.hlsl");

// Where things are in the small buffer that brings numbers back for the log.
static const UINT kReadDrops = 0, kReadCounter = 0x200, kReadCamera = 0x400, kReadDepth = 0x800, kReadBytes = 0x1000;
static const UINT kCameraX = 4;                 // the shaders write the camera's place into pixel (4, 0) of spare map 0

static bool g_ready, g_failed;
static ID3D12RootSignature* g_root;
static ID3D12PipelineState *g_spawnPipeline, *g_updatePipeline, *g_resetPipeline;
static std::map<DXGI_FORMAT, ID3D12PipelineState*> g_drawPipelines;     // one per back buffer format
static ID3D12Resource *g_drops, *g_counter, *g_readback;
static ID3D12CommandAllocator* g_allocators[kFrames];
static ID3D12GraphicsCommandList* g_list;
static ID3D12Fence* g_fence;
static UINT64 g_fenceValues[kFrames], g_nextFence = 1;
static ID3D12DescriptorHeap *g_viewHeap, *g_targetHeap;
static int g_frame;
static LARGE_INTEGER g_lastDraw;
static int g_readbackFrame = -1;
static DWORD g_lastReadback, g_lastDepthLog;
static UINT g_lastCount = 0xffffffff;

static volatile long g_presents;
static long g_spawnPasses, g_framesDrawn, g_framesSkipped;

bool DropsReady() { return g_ready; }
bool IsDropsList(const ID3D12CommandList* list) { return list && list == g_list; }

static ID3D12Resource* MakeWritableBuffer(UINT bytes)
{
    return CreateResource(GameDevice(), D3D12_HEAP_TYPE_DEFAULT, BufferDesc(bytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS),
        D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr);
}

bool InitDrops()
{
    if (g_ready)
        return true;
    ID3D12Device* device = GameDevice();
    if (g_failed || !g_settings.drops || !device || !PositionMap(0))
        return false;
    g_failed = true;                            // until everything below has worked

    D3D12_DESCRIPTOR_RANGE textures = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 4, 0, 0, 0 };
    const D3D12_ROOT_PARAMETER parameters[] = { RootConstants(8), RootUav(0), RootUav(1), RootTable(&textures, 1) };
    HRESULT hr = CreateRootSignature(device, parameters, 4, &g_root);
    if (FAILED(hr))
    {
        Log("B6: drops root signature refused 0x%08lX - drops off", hr);
        return false;
    }
    {
        OurOwnCalls guard;
        hr = CreateComputePipeline(device, g_root, SHADER(drops_csSpawn), &g_spawnPipeline);
        if (SUCCEEDED(hr)) hr = CreateComputePipeline(device, g_root, SHADER(drops_csUpdate), &g_updatePipeline);
        if (SUCCEEDED(hr)) hr = CreateComputePipeline(device, g_root, SHADER(drops_csReset), &g_resetPipeline);
    }
    if (FAILED(hr))
    {
        Log("B6: drops compute pipelines refused 0x%08lX - drops off", hr);
        return false;
    }
    g_drops = MakeWritableBuffer(kMaxDrops * kDropBytes);
    g_counter = MakeWritableBuffer(256);
    g_readback = CreateResource(device, D3D12_HEAP_TYPE_READBACK, BufferDesc(kReadBytes), D3D12_RESOURCE_STATE_COPY_DEST, nullptr);
    if (!g_drops || !g_counter || !g_readback)
    {
        Log("B6: drop buffers could not be made - drops off");
        return false;
    }
    for (auto& allocator : g_allocators)
        if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))))
            return false;
    if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocators[0], nullptr, IID_PPV_ARGS(&g_list))))
        return false;
    g_list->Close();
    if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence))))
        return false;
    const D3D12_DESCRIPTOR_HEAP_DESC views = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 4 * kFrames, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    const D3D12_DESCRIPTOR_HEAP_DESC targets = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 2 * kFrames, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    if (FAILED(device->CreateDescriptorHeap(&views, IID_PPV_ARGS(&g_viewHeap))) || FAILED(device->CreateDescriptorHeap(&targets, IID_PPV_ARGS(&g_targetHeap))))
        return false;

    g_failed = false;
    g_ready = true;
    Log("B6: falling drops ready (%u at most, gravity %.1f units/s2, radius %.3f units, %d units per metre)", kMaxDrops,
        g_settings.DropGravity(), g_settings.DropRadius(), g_settings.worldUnitsPerMetre);
    return true;
}

// ------------------------------------------------------------------ part of the blood pass, every tick

static void BindDropBuffers(ID3D12GraphicsCommandList* list)
{
    list->SetComputeRootUnorderedAccessView(1, g_drops->GetGPUVirtualAddress());
    list->SetComputeRootUnorderedAccessView(2, g_counter->GetGPUVirtualAddress());
}

void ResetDropCounter(ID3D12GraphicsCommandList* list)
{
    list->SetComputeRootSignature(g_root);
    list->SetPipelineState(g_resetPipeline);
    BindDropBuffers(list);
    list->Dispatch(1, 1, 1);
    WaitForWrites(list, g_counter);
}

void SpawnDrops(ID3D12GraphicsCommandList* list, const DropSource& s)
{
    const auto readAsPixel = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    const auto readAnywhere = (D3D12_RESOURCE_STATES)(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    const auto read = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, write = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    Transition(list, s.drips, readAsPixel, readAnywhere);
    Transition(list, s.blood, readAsPixel, readAnywhere);
    Transition(list, s.positions, write, read);
    Transition(list, s.gravity, write, read);

    DropConstants c = { s.seconds, g_settings.DropGravity(), g_settings.DropRadius(), kMaxDrops, s.width, s.height };
    c.tick = s.tick;
    list->SetComputeRootSignature(g_root);
    list->SetPipelineState(g_spawnPipeline);
    list->SetComputeRoot32BitConstants(0, 8, &c, 0);
    BindDropBuffers(list);
    list->SetComputeRootDescriptorTable(3, s.table);
    list->Dispatch((s.width + 7) / 8, (s.height + 7) / 8, 1);

    Transition(list, s.gravity, read, write);
    Transition(list, s.positions, read, write);
    Transition(list, s.blood, readAnywhere, readAsPixel);
    Transition(list, s.drips, readAnywhere, readAsPixel);
    ++g_spawnPasses;
}

// --------------------------------------------------------------------------- every frame, before Present

static ID3D12PipelineState* DrawPipelineFor(DXGI_FORMAT format)
{
    const auto known = g_drawPipelines.find(format);
    if (known != g_drawPipelines.end())
        return known->second;

    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = DrawPipelineDesc(g_root, SHADER(drops_vsDrop), SHADER(drops_psDrop), format);
    D3D12_RENDER_TARGET_BLEND_DESC& blend = d.BlendState.RenderTarget[0];
    blend.BlendEnable = TRUE;
    blend.SrcBlend = D3D12_BLEND_SRC_ALPHA;
    blend.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    blend.BlendOp = D3D12_BLEND_OP_ADD;
    blend.SrcBlendAlpha = D3D12_BLEND_ZERO;
    blend.DestBlendAlpha = D3D12_BLEND_ONE;
    blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;

    ID3D12PipelineState* pipeline = nullptr;
    HRESULT hr;
    {
        OurOwnCalls guard;
        hr = GameDevice()->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&pipeline));
    }
    if (FAILED(hr))
        Log("B6: drop drawing pipeline refused for back buffer format %u (0x%08lX)", format, hr);
    else
        Log("B6: drop drawing pipeline made for back buffer format %u", format);
    return g_drawPipelines[format] = pipeline;
}

static bool g_problemLogged;
static void LogProblemOnce(const char* format, HRESULT hr)
{
    if (!g_problemLogged)
        Log(format, hr);
    g_problemLogged = true;
}

// Numbers for the log, copied back from the GPU a few frames ago.
static void LogReadback()
{
    const uint8_t* memory = nullptr;
    const D3D12_RANGE all = { 0, kReadBytes }, nothing = {};
    if (FAILED(g_readback->Map(0, &all, (void**)&memory)) || !memory)
        return;
    const UINT count = *(const UINT*)(memory + kReadCounter);
    if (GetTickCount() - g_lastDepthLog > 10000)
    {
        g_lastDepthLog = GetTickCount();
        Log("B6: scene depth at the screen centre %.6f (copies so far %ld)", *(const float*)(memory + kReadDepth), SceneDepthCopies());
    }
    if (count != g_lastCount)
    {
        g_lastCount = count;
        const float* camera = (const float*)(memory + kReadCamera) + kCameraX * 4;
        const float* alive = nullptr;
        int index = 0;
        for (int i = 0; i < 16 && !alive; ++i)
        {
            const float* drop = (const float*)(memory + kReadDrops) + i * 8;    // x y z life  vx vy vz size
            if (drop[3] > 0)
            {
                alive = drop;
                index = i;
            }
        }
        if (alive)
            Log("B6: %u drop(s) so far; camera at (%.3f %.3f %.3f); drop %d at (%.3f %.3f %.3f) falling %.3f, %.2f s left", count,
                camera[0], camera[1], camera[2], index, alive[0], alive[1], alive[2], alive[5], alive[3]);
        else
            Log("B6: %u drop(s) so far; camera at (%.3f %.3f %.3f)", count, camera[0], camera[1], camera[2]);
    }
    g_readback->Unmap(0, &nothing);
}

// Copies the first 16 drops, the counter, the camera and one pixel of depth into the readback buffer.
static void RecordReadback(ID3D12Resource* cameraMap, ID3D12Resource* depth)
{
    const auto write = D3D12_RESOURCE_STATE_UNORDERED_ACCESS, copy = D3D12_RESOURCE_STATE_COPY_SOURCE;
    Transition(g_list, g_drops, write, copy);
    Transition(g_list, g_counter, write, copy);
    g_list->CopyBufferRegion(g_readback, kReadDrops, g_drops, 0, 16 * kDropBytes);
    g_list->CopyBufferRegion(g_readback, kReadCounter, g_counter, 0, 4);
    Transition(g_list, g_drops, copy, write);
    Transition(g_list, g_counter, copy, write);

    D3D12_TEXTURE_COPY_LOCATION to = {};
    to.pResource = g_readback;
    to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    to.PlacedFootprint = { kReadCamera, { DXGI_FORMAT_R32G32B32A32_FLOAT, kCameraX + 1, 1, 1, 256 } };
    const D3D12_BOX cameraRow = { 0, 0, 0, kCameraX + 1, 1, 1 };
    const D3D12_TEXTURE_COPY_LOCATION camera = Subresource0(cameraMap);
    Transition(g_list, cameraMap, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, copy);
    g_list->CopyTextureRegion(&to, 0, 0, 0, &camera, &cameraRow);
    if (depth)
    {
        const D3D12_RESOURCE_DESC d = depth->GetDesc();
        const UINT x = (UINT)(d.Width / 2), y = d.Height / 2;
        const D3D12_BOX centre = { x, y, 0, x + 1, y + 1, 1 };
        const D3D12_TEXTURE_COPY_LOCATION from = Subresource0(depth);
        to.PlacedFootprint = { kReadDepth, { DXGI_FORMAT_R32_TYPELESS, 1, 1, 1, 256 } };
        Transition(g_list, depth, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, copy);
        g_list->CopyTextureRegion(&to, 0, 0, 0, &from, &centre);
        Transition(g_list, depth, copy, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    }
    Transition(g_list, cameraMap, copy, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
}

static void RecordDraw(int frame, ID3D12Resource* backBuffer, const D3D12_RESOURCE_DESC& screen, ID3D12PipelineState* pipeline, DropConstants& c)
{
    ID3D12Device* device = GameDevice();
    ID3D12Resource* cameraMap = PositionMap(0);
    ID3D12Resource* depth = SceneDepthCopy();
    const auto write = D3D12_RESOURCE_STATE_UNORDERED_ACCESS, read = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;

    // Textures for the drop shaders: t1 = camera, t2 = scene depth.
    const D3D12_CPU_DESCRIPTOR_HANDLE views = Offset(g_viewHeap->GetCPUDescriptorHandleForHeapStart(), frame * 4, DescriptorStep());
    const D3D12_GPU_DESCRIPTOR_HANDLE table = Offset(g_viewHeap->GetGPUDescriptorHandleForHeapStart(), frame * 4, DescriptorStep());
    const D3D12_SHADER_RESOURCE_VIEW_DESC position = TextureSrv(DXGI_FORMAT_R32G32B32A32_FLOAT), depthView = TextureSrv(DXGI_FORMAT_R32_FLOAT);
    device->CreateShaderResourceView(nullptr, &position, views);
    device->CreateShaderResourceView(cameraMap, &position, Offset(views, 1, DescriptorStep()));
    device->CreateShaderResourceView(depth, depth ? &depthView : &position, Offset(views, 2, DescriptorStep()));
    device->CreateShaderResourceView(nullptr, &position, Offset(views, 3, DescriptorStep()));
    c.a = depth ? 1 : 0;

    const D3D12_CPU_DESCRIPTOR_HANDLE target = Offset(g_targetHeap->GetCPUDescriptorHandleForHeapStart(), frame, TargetStep());
    device->CreateRenderTargetView(backBuffer, nullptr, target);
    Transition(g_list, backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES);
    Transition(g_list, cameraMap, write, read);

    const D3D12_VIEWPORT viewport = { 0, 0, (float)screen.Width, (float)screen.Height, 0, 1 };
    const D3D12_RECT scissor = { 0, 0, (LONG)screen.Width, (LONG)screen.Height };
    g_list->SetGraphicsRootSignature(g_root);
    g_list->SetPipelineState(pipeline);
    g_list->SetGraphicsRoot32BitConstants(0, 8, &c, 0);
    g_list->SetGraphicsRootUnorderedAccessView(1, g_drops->GetGPUVirtualAddress());
    g_list->SetGraphicsRootUnorderedAccessView(2, g_counter->GetGPUVirtualAddress());
    g_list->SetGraphicsRootDescriptorTable(3, table);
    g_list->RSSetViewports(1, &viewport);
    g_list->RSSetScissorRects(1, &scissor);
    g_list->OMSetRenderTargets(1, &target, FALSE, nullptr);
    g_list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    g_list->DrawInstanced(4, kMaxDrops, 0, 0);

    static bool s_depthLogged;
    if (depth && !s_depthLogged)
    {
        s_depthLogged = true;
        Log("B6: drops now hide behind the scene depth (our copy)");
    }
    if (GetTickCount() - g_lastReadback > 2000 && g_readbackFrame < 0)
    {
        g_lastReadback = GetTickCount();
        RecordReadback(cameraMap, depth);
        g_readbackFrame = frame;
    }

    Transition(g_list, cameraMap, read, write);
    Transition(g_list, backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES);

    // Empty the camera pixel, so that a scene without wrestlers does not draw drops with an old camera.
    const D3D12_CPU_DESCRIPTOR_HANDLE cameraTarget = Offset(g_targetHeap->GetCPUDescriptorHandleForHeapStart(), kFrames + frame, TargetStep());
    const D3D12_RENDER_TARGET_VIEW_DESC cameraView = TextureRtv(DXGI_FORMAT_R32G32B32A32_FLOAT);
    device->CreateRenderTargetView(cameraMap, &cameraView, cameraTarget);
    const float black[4] = {};
    const D3D12_RECT cameraPixel = { kCameraX, 0, kCameraX + 1, 1 };
    Transition(g_list, cameraMap, write, D3D12_RESOURCE_STATE_RENDER_TARGET);
    g_list->ClearRenderTargetView(cameraTarget, black, 1, &cameraPixel);
    Transition(g_list, cameraMap, D3D12_RESOURCE_STATE_RENDER_TARGET, write);
}

static void DrawInto(ID3D12Resource* backBuffer, ID3D12CommandQueue* queue)
{
    ScopedLock lock(PassLock());
    const int frame = g_frame;
    LARGE_INTEGER now, perSecond;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&perSecond);
    if (g_fence->GetCompletedValue() < g_fenceValues[frame])
    {
        ++g_framesSkipped;
        return;
    }
    if (g_readbackFrame >= 0 && g_fence->GetCompletedValue() >= g_fenceValues[g_readbackFrame])
    {
        LogReadback();
        g_readbackFrame = -1;
    }

    const float seconds = g_lastDraw.QuadPart ? (float)(now.QuadPart - g_lastDraw.QuadPart) / (float)perSecond.QuadPart : 0.0f;
    g_lastDraw = now;
    g_frame = (frame + 1) % kFrames;
    const D3D12_RESOURCE_DESC screen = backBuffer->GetDesc();
    ID3D12PipelineState* pipeline = DrawPipelineFor(screen.Format);

    DropConstants c = { seconds < 0.05f ? seconds : 0.05f, g_settings.DropGravity(), g_settings.DropRadius(), kMaxDrops };
    c.screenWidth = (float)screen.Width;
    c.screenHeight = (float)screen.Height;

    HRESULT hr;
    {
        OurOwnCalls guard;
        g_allocators[frame]->Reset();
        g_list->Reset(g_allocators[frame], g_updatePipeline);
        g_list->SetDescriptorHeaps(1, &g_viewHeap);
        g_list->SetComputeRootSignature(g_root);
        g_list->SetComputeRoot32BitConstants(0, 8, &c, 0);
        BindDropBuffers(g_list);
        g_list->Dispatch(kMaxDrops / kGroupSize, 1, 1);
        WaitForWrites(g_list, g_drops);
        if (pipeline)
            RecordDraw(frame, backBuffer, screen, pipeline, c);
        hr = g_list->Close();
    }
    if (FAILED(hr))
    {
        if (CountPassError() <= 5)
            Log("B6: closing the drops list failed 0x%08lX", hr);
        return;
    }
    Submit(queue, g_list, g_fence, g_fenceValues[frame], g_nextFence);
    ++g_framesDrawn;
}

void DrawFallingDrops(IDXGISwapChain* swapChain)
{
    if (!g_ready || OurOwnCalls::Active())
        return;
    CountUp(g_presents);

    // Drawing into the back buffer must happen on the queue that shows it.
    ID3D12CommandQueue* queue = nullptr;
    HRESULT hr = swapChain->GetDevice(IID_PPV_ARGS(&queue));
    if (FAILED(hr) || !queue)
    {
        queue = GameQueue();
        if (!queue)
        {
            LogProblemOnce("B6: no queue yet for the drops (swap chain said 0x%08lX)", hr);
            return;
        }
        queue->AddRef();
        static bool s_logged;
        if (!s_logged)
            Log("B6: the swap chain does not give its queue (0x%08lX) - drawing on the game's DIRECT queue", hr);
        s_logged = true;
    }

    IDXGISwapChain3* chain = nullptr;
    hr = swapChain->QueryInterface(IID_PPV_ARGS(&chain));
    if (FAILED(hr) || !chain)
    {
        LogProblemOnce("B6: swap chain is not an IDXGISwapChain3 (0x%08lX) - drops not drawn", hr);
    }
    else
    {
        ID3D12Resource* backBuffer = nullptr;
        hr = chain->GetBuffer(chain->GetCurrentBackBufferIndex(), IID_PPV_ARGS(&backBuffer));
        if (FAILED(hr) || !backBuffer)
            LogProblemOnce("B6: back buffer not available (0x%08lX) - drops not drawn", hr);
        else
            DrawInto(backBuffer, queue);
        SafeRelease(backBuffer);
    }
    SafeRelease(chain);
    queue->Release();
}

void ReportDrops()
{
    Log("B6: drops %s; spawn passes %ld; presents seen %ld, drop frames drawn %ld, skipped (GPU busy) %ld",
        g_ready ? "ON" : g_failed ? "BROKEN (off)" : "not started", g_spawnPasses, g_presents, g_framesDrawn, g_framesSkipped);
}
