#include "watcher.h"
#include "gravity.h"
#include "hires.h"
#include "hooks.h"
#include "log.h"
#include "scene_depth.h"
#include "settings.h"

static HRESULT(STDMETHODCALLTYPE* Orig_CreateGraphicsPipelineState)(ID3D12Device*, const D3D12_GRAPHICS_PIPELINE_STATE_DESC*, REFIID, void**);
static HRESULT(STDMETHODCALLTYPE* Orig_CreateComputePipelineState)(ID3D12Device*, const D3D12_COMPUTE_PIPELINE_STATE_DESC*, REFIID, void**);
static HRESULT(STDMETHODCALLTYPE* Orig_CreatePipelineState)(ID3D12Device2*, const D3D12_PIPELINE_STATE_STREAM_DESC*, REFIID, void**);
static void(STDMETHODCALLTYPE* Orig_CreateShaderResourceView)(ID3D12Device*, ID3D12Resource*, const D3D12_SHADER_RESOURCE_VIEW_DESC*, D3D12_CPU_DESCRIPTOR_HANDLE);
static void(STDMETHODCALLTYPE* Orig_CreateUnorderedAccessView)(ID3D12Device*, ID3D12Resource*, ID3D12Resource*, const D3D12_UNORDERED_ACCESS_VIEW_DESC*, D3D12_CPU_DESCRIPTOR_HANDLE);
static void(STDMETHODCALLTYPE* Orig_CreateRenderTargetView)(ID3D12Device*, ID3D12Resource*, const D3D12_RENDER_TARGET_VIEW_DESC*, D3D12_CPU_DESCRIPTOR_HANDLE);
static void(STDMETHODCALLTYPE* Orig_DrawInstanced)(ID3D12GraphicsCommandList*, UINT, UINT, UINT, UINT);
static void(STDMETHODCALLTYPE* Orig_DrawIndexedInstanced)(ID3D12GraphicsCommandList*, UINT, UINT, UINT, INT, UINT);
static void(STDMETHODCALLTYPE* Orig_Dispatch)(ID3D12GraphicsCommandList*, UINT, UINT, UINT);
static void(STDMETHODCALLTYPE* Orig_ExecuteIndirect)(ID3D12GraphicsCommandList*, ID3D12CommandSignature*, UINT, ID3D12Resource*, UINT64, ID3D12Resource*, UINT64);
static void(STDMETHODCALLTYPE* Orig_SetPipelineState)(ID3D12GraphicsCommandList*, ID3D12PipelineState*);
static void(STDMETHODCALLTYPE* Orig_OMSetRenderTargets)(ID3D12GraphicsCommandList*, UINT, const D3D12_CPU_DESCRIPTOR_HANDLE*, BOOL, const D3D12_CPU_DESCRIPTOR_HANDLE*);

static DWORD g_startTick;
static double Seconds() { return (GetTickCount() - g_startTick) / 1000.0; }

// Many arrays below are filled by several threads at once without a lock: a thread first claims a number
// with InterlockedIncrement and then writes only its own slot. Used = how many slots may be read.
static int Used(long count, int capacity) { return count < capacity ? (int)count : capacity; }

// =============================================================================== recognising shaders

static const int kMaxShaders = 512;
static GameShader g_shaders[kMaxShaders];
static int g_shaderCount;

static int HexDigit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Lines look like:  2c0828a36618ce1a56592d22b006e89d body 02_ps 4 15 grav
static bool ParseShaderLine(const char* line, GameShader& shader)
{
    if (strlen(line) < 34 || line[0] == '#')
        return false;
    memset(&shader, 0, sizeof(shader));
    for (int i = 0; i < 16; ++i)
    {
        const int high = HexDigit(line[i * 2]), low = HexDigit(line[i * 2 + 1]);
        if (high < 0 || low < 0)
            return false;
        shader.digest[i] = (uint8_t)(high * 16 + low);
    }
    char group[16] = {}, file[16] = {};
    if (sscanf_s(line + 32, " %15s %15s", group, (unsigned)sizeof(group), file, (unsigned)sizeof(file)) < 2)
        return false;
    _snprintf_s(shader.name, _TRUNCATE, "%s %s", group, file);
    shader.isLiquid = strcmp(group, "liquid") == 0;
    shader.isGear = strcmp(group, "gear") == 0;
    shader.usesGravityMaps = strstr(line + 32, " grav") != nullptr;
    return true;
}

static void LoadShaderFingerprints()
{
    char path[MAX_PATH];
    _snprintf_s(path, _TRUNCATE, "%s\\hardway_shaders.txt", PluginFolder());
    FILE* file = nullptr;
    if (fopen_s(&file, path, "r") != 0 || !file)
    {
        Log("B2: no %s - pipelines cannot be recognised", path);
        return;
    }
    char line[256];
    while (g_shaderCount < kMaxShaders && fgets(line, sizeof(line), file))
        if (ParseShaderLine(line, g_shaders[g_shaderCount]))
            ++g_shaderCount;
    fclose(file);
    Log("B2: %d shader fingerprints loaded", g_shaderCount);
}

// A compiled shader starts with "DXBC" and then its 16-byte checksum.
static bool IsCompiledShader(const void* code, size_t size) { return code && size >= 32 && memcmp(code, "DXBC", 4) == 0; }

static GameShader* FindShader(const void* code, size_t size)
{
    if (!IsCompiledShader(code, size))
        return nullptr;
    for (int i = 0; i < g_shaderCount; ++i)
        if (memcmp((const uint8_t*)code + 4, g_shaders[i].digest, 16) == 0)
            return &g_shaders[i];
    return nullptr;
}

// ---- pipeline -> shader: a small hash table, looked up on every SetPipelineState, so it must be quick

static const uint32_t kPipelineSlots = 8192;    // a power of two, twice what we ever store
static ID3D12PipelineState* volatile g_pipelineKeys[kPipelineSlots];
static GameShader* volatile g_pipelineShaders[kPipelineSlots];
static volatile long g_pipelinesSeen, g_pipelinesKnown;

static uint32_t PipelineSlot(ID3D12PipelineState* pipeline)
{
    return ((uint32_t)((uintptr_t)pipeline >> 4) * 0x9E3779B1u) & (kPipelineSlots - 1);
}

static void RememberPipeline(GameShader* shader, ID3D12PipelineState* pipeline)
{
    CountUp(shader->pipelines);
    if (CountUp(g_pipelinesKnown) > (long)kPipelineSlots / 2)
        return;
    uint32_t slot = PipelineSlot(pipeline);
    for (uint32_t tries = 0; tries < kPipelineSlots; ++tries, slot = (slot + 1) & (kPipelineSlots - 1))
    {
        void* before = InterlockedCompareExchangePointer((void* volatile*)&g_pipelineKeys[slot], pipeline, nullptr);
        if (!before || before == pipeline)
        {
            g_pipelineShaders[slot] = shader;
            return;
        }
    }
}

static GameShader* ShaderOf(ID3D12PipelineState* pipeline)
{
    if (!g_pipelinesKnown)
        return nullptr;
    uint32_t slot = PipelineSlot(pipeline);
    for (uint32_t tries = 0; tries < kPipelineSlots; ++tries, slot = (slot + 1) & (kPipelineSlots - 1))
    {
        if (g_pipelineKeys[slot] == pipeline)
            return g_pipelineShaders[slot];
        if (!g_pipelineKeys[slot])
            return nullptr;
    }
    return nullptr;
}

// ---- the pixel shader checksum of (nearly) every pipeline, so that unknown ones can be named in the log

static const int kMaxPixelShaders = 4096;
static struct { ID3D12PipelineState* pipeline; uint8_t digest[16]; } g_pixelShaders[kMaxPixelShaders];
static volatile long g_pixelShaderCount;

static void RememberPixelShader(ID3D12PipelineState* pipeline, const void* code, size_t size)
{
    if (!code || size < 32)
        return;
    const long index = CountUp(g_pixelShaderCount) - 1;
    if (index >= kMaxPixelShaders)
        return;
    memcpy(g_pixelShaders[index].digest, (const uint8_t*)code + 4, 16);
    g_pixelShaders[index].pipeline = pipeline;
}

static const uint8_t* PixelShaderDigest(ID3D12PipelineState* pipeline)
{
    for (int i = Used(g_pixelShaderCount, kMaxPixelShaders) - 1; i >= 0; --i)
        if (g_pixelShaders[i].pipeline == pipeline)
            return g_pixelShaders[i].digest;
    return nullptr;
}

// ---- hooks: the game makes a pipeline

static HRESULT STDMETHODCALLTYPE Hook_CreateGraphicsPipelineState(ID3D12Device* device, const D3D12_GRAPHICS_PIPELINE_STATE_DESC* desc, REFIID iid, void** result)
{
    const HRESULT hr = Orig_CreateGraphicsPipelineState(device, desc, iid, result);
    CountUp(g_pipelinesSeen);
    if (FAILED(hr) || !desc || !result || !*result)
        return hr;

    auto* pipeline = (ID3D12PipelineState*)*result;
    RememberPixelShader(pipeline, desc->PS.pShaderBytecode, desc->PS.BytecodeLength);
    GameShader* shader = FindShader(desc->PS.pShaderBytecode, desc->PS.BytecodeLength);
    if (!shader)
        shader = FindShader(desc->VS.pShaderBytecode, desc->VS.BytecodeLength);
    if (!shader)
        return hr;

    RememberPipeline(shader, pipeline);
    if (shader->isLiquid)
    {
        const D3D12_RENDER_TARGET_BLEND_DESC& b = desc->BlendState.RenderTarget[0];
        Log("B2: %s pipeline: blend %s  colour src %d dst %d op %d | alpha src %d dst %d op %d | write mask 0x%X | RT format %u | independent %d",
            shader->name, b.BlendEnable ? "ON" : "off", b.SrcBlend, b.DestBlend, b.BlendOp, b.SrcBlendAlpha, b.DestBlendAlpha,
            b.BlendOpAlpha, b.RenderTargetWriteMask, desc->RTVFormats[0], desc->BlendState.IndependentBlendEnable);
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_CreateComputePipelineState(ID3D12Device* device, const D3D12_COMPUTE_PIPELINE_STATE_DESC* desc, REFIID iid, void** result)
{
    const HRESULT hr = Orig_CreateComputePipelineState(device, desc, iid, result);
    if (FAILED(hr) || !desc || !result || !*result)
        return hr;
    if (GameShader* shader = FindShader(desc->CS.pShaderBytecode, desc->CS.BytecodeLength))
    {
        RememberPipeline(shader, (ID3D12PipelineState*)*result);
        Log("B2: compute pipeline %p uses %s", *result, shader->name);
    }
    return hr;
}

// The newer way to make a pipeline: the description is a packed stream of parts of different sizes. We
// do not decode the stream; we look at every 8-byte step for "pointer to a compiled shader + its size".
static HRESULT STDMETHODCALLTYPE Hook_CreatePipelineState(ID3D12Device2* device, const D3D12_PIPELINE_STATE_STREAM_DESC* desc, REFIID iid, void** result)
{
    const HRESULT hr = Orig_CreatePipelineState(device, desc, iid, result);
    CountUp(g_pipelinesSeen);
    if (FAILED(hr) || !result || !*result || !desc || !desc->pPipelineStateSubobjectStream)
        return hr;

    auto* pipeline = (ID3D12PipelineState*)*result;
    const uint8_t* stream = (const uint8_t*)desc->pPipelineStateSubobjectStream;
    for (size_t at = 0; at + sizeof(D3D12_SHADER_BYTECODE) <= desc->SizeInBytes; at += 8)
    {
        const D3D12_SHADER_BYTECODE& part = *(const D3D12_SHADER_BYTECODE*)(stream + at);
        if (!part.pShaderBytecode || part.BytecodeLength < 32 || part.BytecodeLength >= 64 * 1024 * 1024)
            continue;
        if (GameShader* shader = FindShader(part.pShaderBytecode, part.BytecodeLength))
        {
            RememberPipeline(shader, pipeline);
            return hr;
        }
        if (IsCompiledShader(part.pShaderBytecode, part.BytecodeLength) && !PixelShaderDigest(pipeline))
            RememberPixelShader(pipeline, part.pShaderBytecode, part.BytecodeLength);
    }
    return hr;
}

// ============================================================================ the wrestlers' blood textures

struct BloodTexture
{
    ID3D12Resource* resource;
    bool head;                  // false = body
    int wrestler;               // 1, 2, 3, ... in the order the textures appear
    double madeAt;
    volatile long srv, rtv, uav;
    volatile long draws, copies;
    int match;
};

static const int kMaxBloodTextures = 64;     // a power of two
static BloodTexture g_blood[kMaxBloodTextures];
static volatile long g_bloodCount;
static volatile long g_workingMaps;
static int g_wrestlers;
static int g_match;
static double g_lastBloodMadeAt = -100.0;

static const char* PartName(const BloodTexture& t) { return t.head ? "HEAD" : "BODY"; }

bool LooksLikeWrestlerBlood(const D3D12_RESOURCE_DESC* d, int scale)
{
    if (!d || d->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d->Format != DXGI_FORMAT_R8G8B8A8_UNORM
        || !(d->Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) || d->DepthOrArraySize != 1 || d->Height != 512u * scale)
        return false;
    return (d->Width == 512u * scale && d->MipLevels == 8) || (d->Width == 1024u * scale && d->MipLevels == 9);
}

static BloodTexture* FindBlood(ID3D12Resource* resource)
{
    if (resource)
        for (int i = 0; i < Used(g_bloodCount, kMaxBloodTextures); ++i)
            if (g_blood[i].resource == resource)
                return &g_blood[i];
    return nullptr;
}

void NoteWrestlerBlood(ID3D12Resource* resource, const D3D12_RESOURCE_DESC& desc)
{
    if (!LooksLikeWrestlerBlood(&desc, g_settings.hiRes))
        return;
    // The game reuses addresses: an older texture that lived here is gone.
    while (BloodTexture* old = FindBlood(resource))
        old->resource = nullptr;
    // When the list is full, the oldest texture makes room.
    const long index = (CountUp(g_bloodCount) - 1) & (kMaxBloodTextures - 1);

    const double now = Seconds();
    const bool head = desc.Width == desc.Height;

    // The game makes all blood textures of a match in one go. A pause of 5 seconds means a new match.
    if (now - g_lastBloodMadeAt > 5.0 || g_match == 0)
        ++g_match;

    // One head + one body = one wrestler. A second texture of the same kind belongs to the next one.
    bool nextWrestler = now - g_lastBloodMadeAt > 1.0 || g_wrestlers == 0;
    for (int i = 0; i < Used(g_bloodCount, kMaxBloodTextures) && !nextWrestler; ++i)
        nextWrestler = g_blood[i].wrestler == g_wrestlers && g_blood[i].head == head;
    if (nextWrestler)
        ++g_wrestlers;
    g_lastBloodMadeAt = now;

    BloodTexture& t = g_blood[index];
    t.head = head;
    t.wrestler = g_wrestlers;
    t.madeAt = now;
    t.match = g_match;
    t.srv = t.rtv = t.uav = t.draws = t.copies = 0;
    t.resource = resource;
    Log("B2: wrestler %d %s blood texture %p made at %.1f s (%llu x %u, %u mips)", t.wrestler, PartName(t), resource, now,
        desc.Width, desc.Height, desc.MipLevels);
}

bool IsWrestlerBlood(ID3D12Resource* resource)
{
    if (!FindBlood(resource))
        return false;
    const D3D12_RESOURCE_DESC now = resource->GetDesc();    // the address may be something else by now
    return LooksLikeWrestlerBlood(&now, g_settings.hiRes);
}

int WrestlerOf(ID3D12Resource* resource) { const BloodTexture* t = FindBlood(resource); return t ? t->wrestler : 0; }
int MatchOf(ID3D12Resource* resource) { const BloodTexture* t = FindBlood(resource); return t ? t->match : 0; }
int CurrentMatch() { return g_match; }
void NoteWorkingMap() { CountUp(g_workingMaps); }

void NoteCopyIntoBlood(ID3D12Resource* to, ID3D12Resource* from, const char* how)
{
    BloodTexture* t = FindBlood(to);
    if (!t || CountUp(t->copies) > 6)
        return;
    const D3D12_RESOURCE_DESC d = from ? from->GetDesc() : D3D12_RESOURCE_DESC{};
    Log("B2: %.1f s  %s INTO wrestler %d %s, from a %s %llu x %u (format %u, flags 0x%X)", Seconds(), how, t->wrestler, PartName(*t),
        d.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER ? "BUFFER" : "texture", d.Width, d.Height, d.Format, d.Flags);
}

// ---- hooks: the game makes a view ("how to read / draw into this texture")

static const int kMaxBloodTargets = 512;
static struct { SIZE_T handle; BloodTexture* volatile texture; UINT mip; } g_bloodTargets[kMaxBloodTargets];
static volatile long g_bloodTargetCount;

// Which blood texture is behind this render target handle? -1 = none.
static int FindBloodTarget(SIZE_T handle)
{
    for (int i = Used(g_bloodTargetCount, kMaxBloodTargets) - 1; i >= 0; --i)
        if (g_bloodTargets[i].handle == handle)
            return g_bloodTargets[i].texture ? i : -1;
    return -1;
}

static void STDMETHODCALLTYPE Hook_CreateShaderResourceView(ID3D12Device* device, ID3D12Resource* resource, const D3D12_SHADER_RESOURCE_VIEW_DESC* desc, D3D12_CPU_DESCRIPTOR_HANDLE handle)
{
    Orig_CreateShaderResourceView(device, resource, desc, handle);
    if (BloodTexture* t = FindBlood(resource))
        CountUp(t->srv);
}

static void STDMETHODCALLTYPE Hook_CreateUnorderedAccessView(ID3D12Device* device, ID3D12Resource* resource, ID3D12Resource* counter, const D3D12_UNORDERED_ACCESS_VIEW_DESC* desc, D3D12_CPU_DESCRIPTOR_HANDLE handle)
{
    Orig_CreateUnorderedAccessView(device, resource, counter, desc, handle);
    BloodTexture* t = FindBlood(resource);
    if (t && CountUp(t->uav) <= 12)
        Log("B2: wrestler %d %s gets a UAV (compute writes it), mip %u", t->wrestler, PartName(*t),
            desc && desc->ViewDimension == D3D12_UAV_DIMENSION_TEXTURE2D ? desc->Texture2D.MipSlice : 0);
}

static void STDMETHODCALLTYPE Hook_CreateRenderTargetView(ID3D12Device* device, ID3D12Resource* resource, const D3D12_RENDER_TARGET_VIEW_DESC* desc, D3D12_CPU_DESCRIPTOR_HANDLE handle)
{
    Orig_CreateRenderTargetView(device, resource, desc, handle);

    if (OurOwnCalls::Active())
        return;

    BloodTexture* t = IsWrestlerBlood(resource) ? FindBlood(resource) : nullptr;
    int index = -1;
    for (int i = 0; i < Used(g_bloodTargetCount, kMaxBloodTargets) && index < 0; ++i)
        if (g_bloodTargets[i].handle == handle.ptr)
            index = i;

    if (!t)
    {
        if (index >= 0)
            g_bloodTargets[index].texture = nullptr;    // the handle now belongs to another texture
        return;
    }
    if (index < 0)
        index = CountUp(g_bloodTargetCount) - 1;
    if (index >= kMaxBloodTargets)
        return;
    const UINT mip = desc && desc->ViewDimension == D3D12_RTV_DIMENSION_TEXTURE2D ? desc->Texture2D.MipSlice : 0;
    g_bloodTargets[index].texture = t;
    g_bloodTargets[index].mip = mip;
    g_bloodTargets[index].handle = handle.ptr;
    if (CountUp(t->rtv) <= 12)
        Log("B2: wrestler %d %s gets an RTV (drawn into), mip %u", t->wrestler, PartName(*t), mip);
}

// ==================================================================================== following the drawing

// What the command list this thread is filling has set. The game fills several lists at the same time,
// one per thread, so each thread keeps its own notes.
struct ListState
{
    ID3D12GraphicsCommandList* list;
    GameShader* shader;                 // null = a shader we do not know
    GameShader* simulation;             // set while one of the "liquid ..._cs" shaders is active
    ID3D12PipelineState* pipeline;
    SIZE_T target;                      // first render target
    SIZE_T depth;                       // depth buffer
};
static thread_local ListState t_state;

// ---- who draws into the blood textures (this is how the game's blood painters were found)

static struct { GameShader* shader; BloodTexture* texture; UINT mip; volatile long draws; } g_painters[128];
static volatile long g_painterCount;
static struct { char key[48]; } g_strangers[64];
static volatile long g_strangerCount, g_strangerDraws;

static void NotePainter(GameShader* shader, BloodTexture* t, UINT mip)
{
    const int used = Used(g_painterCount, _countof(g_painters));
    for (int i = 0; i < used; ++i)
    {
        if (g_painters[i].shader == shader && g_painters[i].texture == t && g_painters[i].mip == mip)
        {
            CountUp(g_painters[i].draws);
            return;
        }
    }
    const long index = CountUp(g_painterCount) - 1;
    if (index >= (long)_countof(g_painters))
        return;
    g_painters[index].shader = shader;
    g_painters[index].texture = t;
    g_painters[index].mip = mip;
    g_painters[index].draws = 1;
    Log("B2: %.1f s  painter pass %s DRAWS INTO wrestler %d %s (mip %u)", Seconds(), shader->name, t->wrestler, PartName(*t), mip);
}

static void NoteStranger(ID3D12PipelineState* pipeline, BloodTexture* t, UINT mip)
{
    CountUp(g_strangerDraws);
    char digest[40] = "no-pixel-shader-recorded";
    if (const uint8_t* d = pipeline ? PixelShaderDigest(pipeline) : nullptr)
        for (int i = 0; i < 16; ++i)
            _snprintf_s(digest + i * 2, 3, _TRUNCATE, "%02x", d[i]);

    char key[48];
    _snprintf_s(key, _TRUNCATE, "%.32s%c%u", digest, t->head ? 'H' : 'B', mip);
    for (int i = 0; i < Used(g_strangerCount, _countof(g_strangers)); ++i)
        if (strcmp(g_strangers[i].key, key) == 0)
            return;
    const long index = CountUp(g_strangerCount) - 1;
    if (index >= (long)_countof(g_strangers))
        return;
    strcpy_s(g_strangers[index].key, key);
    Log("B2: %.1f s  UNRECOGNISED pass (pixel shader %s) draws into wrestler %d %s (mip %u)", Seconds(), digest, t->wrestler, PartName(*t), mip);
}

static void NoteDraw(ID3D12GraphicsCommandList* list)
{
    if (t_state.list != list || !t_state.target || !g_bloodTargetCount)
        return;
    const int target = FindBloodTarget(t_state.target);
    BloodTexture* t = target >= 0 ? g_bloodTargets[target].texture : nullptr;
    if (!t)
        return;
    CountUp(t->draws);
    if (t_state.shader && t_state.shader->isLiquid)
        NotePainter(t_state.shader, t, g_bloodTargets[target].mip);
    else
        NoteStranger(t_state.pipeline, t, g_bloodTargets[target].mip);
}

// ---- how often the game's own blood simulation runs

static struct { GameShader* volatile shader; volatile long runs; double first, last; } g_simulations[16];
static volatile long g_simulationCount;

static void NoteSimulation(GameShader* shader)
{
    const double now = Seconds();
    for (int i = 0; i < Used(g_simulationCount, _countof(g_simulations)); ++i)
    {
        if (g_simulations[i].shader == shader)
        {
            CountUp(g_simulations[i].runs);
            g_simulations[i].last = now;
            return;
        }
    }
    const long index = CountUp(g_simulationCount) - 1;
    if (index < (long)_countof(g_simulations))
    {
        g_simulations[index].runs = 1;
        g_simulations[index].first = g_simulations[index].last = now;
        g_simulations[index].shader = shader;
    }
    Log("B2: %.1f s  the blood SIMULATION step %s RUNS (first dispatch)", now, shader->name);
}

// ---- hooks: the game fills a command list

static void STDMETHODCALLTYPE Hook_SetPipelineState(ID3D12GraphicsCommandList* list, ID3D12PipelineState* pipeline)
{
    Orig_SetPipelineState(list, pipeline);
    if (t_state.list != list)
    {
        t_state.list = list;
        t_state.target = 0;
    }
    t_state.shader = ShaderOf(pipeline);
    t_state.pipeline = pipeline;
    t_state.simulation = t_state.shader && strstr(t_state.shader->name, "_cs") ? t_state.shader : nullptr;
}

static void STDMETHODCALLTYPE Hook_OMSetRenderTargets(ID3D12GraphicsCommandList* list, UINT count, const D3D12_CPU_DESCRIPTOR_HANDLE* targets, BOOL single, const D3D12_CPU_DESCRIPTOR_HANDLE* depth)
{
    Orig_OMSetRenderTargets(list, count, targets, single, depth);

    const SIZE_T target = count && targets ? targets->ptr : 0;
    HiResTargetsBound(list, target && FindBloodTarget(target) >= 0);

    if (t_state.list != list)
    {
        t_state.list = list;
        t_state.shader = nullptr;
    }
    t_state.target = target;
    t_state.depth = depth ? depth->ptr : 0;
    if (t_state.depth)
        SceneDepthBound(list, t_state.depth);
}

// A number that is the same every frame for the same piece of mesh. The clothes shaders use it to tell
// one piece of clothing from another. (The constants are the usual xxHash primes.)
static uint32_t MeshNumber(uint32_t count, uint32_t start, uint32_t baseVertex)
{
    const uint32_t h = count * 0x9E3779B1u ^ start * 0x85EBCA77u ^ baseVertex * 0xC2B2AE3Du;
    return h ^ (h >> 15);
}

static bool BeforeDraw(ID3D12GraphicsCommandList* list, uint32_t meshNumber)
{
    if (t_state.list != list || !t_state.shader)
        return false;
    return BeginGravityDraw(list, *t_state.shader, t_state.depth, meshNumber);
}

static void STDMETHODCALLTYPE Hook_DrawInstanced(ID3D12GraphicsCommandList* list, UINT vertices, UINT instances, UINT startVertex, UINT startInstance)
{
    NoteDraw(list);
    const bool ours = BeforeDraw(list, MeshNumber(vertices, startVertex, 0));
    Orig_DrawInstanced(list, vertices, instances, startVertex, startInstance);
    if (ours)
        EndGravityDraw(list);
}

static void STDMETHODCALLTYPE Hook_DrawIndexedInstanced(ID3D12GraphicsCommandList* list, UINT indices, UINT instances, UINT startIndex, INT baseVertex, UINT startInstance)
{
    NoteDraw(list);
    const bool ours = BeforeDraw(list, MeshNumber(indices, startIndex, (uint32_t)baseVertex));
    Orig_DrawIndexedInstanced(list, indices, instances, startIndex, baseVertex, startInstance);
    if (ours)
        EndGravityDraw(list);
}

static void STDMETHODCALLTYPE Hook_ExecuteIndirect(ID3D12GraphicsCommandList* list, ID3D12CommandSignature* signature, UINT maxCount, ID3D12Resource* arguments, UINT64 argumentOffset, ID3D12Resource* countBuffer, UINT64 countOffset)
{
    const bool ringMat = t_state.list == list && t_state.shader && t_state.shader->IsRingMat();
    const bool ours = BeforeDraw(list, 0);
    if (ringMat)
        NoteRingMatIndirect(ours);
    Orig_ExecuteIndirect(list, signature, maxCount, arguments, argumentOffset, countBuffer, countOffset);
    if (ours)
        EndGravityDraw(list);
}

static void STDMETHODCALLTYPE Hook_Dispatch(ID3D12GraphicsCommandList* list, UINT x, UINT y, UINT z)
{
    if (t_state.simulation)
        NoteSimulation(t_state.simulation);
    Orig_Dispatch(list, x, y, z);
}

// ================================================================================================= set-up

void InstallWatchHooks(ID3D12Device* device)
{
    g_startTick = GetTickCount();
    LoadShaderFingerprints();

    Hook(device, DeviceSlot::CreateGraphicsPipelineState, Hook_CreateGraphicsPipelineState, &Orig_CreateGraphicsPipelineState, "CreateGraphicsPipelineState");
    Hook(device, DeviceSlot::CreateComputePipelineState, Hook_CreateComputePipelineState, &Orig_CreateComputePipelineState, "CreateComputePipelineState");
    Hook(device, DeviceSlot::CreateShaderResourceView, Hook_CreateShaderResourceView, &Orig_CreateShaderResourceView, "CreateShaderResourceView");
    Hook(device, DeviceSlot::CreateUnorderedAccessView, Hook_CreateUnorderedAccessView, &Orig_CreateUnorderedAccessView, "CreateUnorderedAccessView");
    Hook(device, DeviceSlot::CreateRenderTargetView, Hook_CreateRenderTargetView, &Orig_CreateRenderTargetView, "CreateRenderTargetView");
    if (g_settings.drops)
        InstallSceneDepthHook(device);

    ID3D12Device2* device2 = nullptr;
    if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&device2))) && device2)
    {
        Hook(device2, DeviceSlot::CreatePipelineState, Hook_CreatePipelineState, &Orig_CreatePipelineState, "CreatePipelineState (stream)");
        device2->Release();
    }

    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    if (SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))
        && SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_PPV_ARGS(&list))))
    {
        Hook(list, ListSlot::DrawInstanced, Hook_DrawInstanced, &Orig_DrawInstanced, "DrawInstanced");
        Hook(list, ListSlot::DrawIndexedInstanced, Hook_DrawIndexedInstanced, &Orig_DrawIndexedInstanced, "DrawIndexedInstanced");
        Hook(list, ListSlot::Dispatch, Hook_Dispatch, &Orig_Dispatch, "Dispatch");
        Hook(list, ListSlot::ExecuteIndirect, Hook_ExecuteIndirect, &Orig_ExecuteIndirect, "ExecuteIndirect");
        Hook(list, ListSlot::SetPipelineState, Hook_SetPipelineState, &Orig_SetPipelineState, "SetPipelineState");
        if (g_settings.gravity)
            InstallGravityListHooks(list);
        Hook(list, ListSlot::OMSetRenderTargets, Hook_OMSetRenderTargets, &Orig_OMSetRenderTargets, "OMSetRenderTargets");
        if (g_settings.hiRes > 1)
            InstallHiResHooks(list);
        list->Close();
    }
    else
    {
        Log("B2: could not make a command list - draws cannot be followed");
    }
    SafeRelease(list);
    SafeRelease(allocator);

    if (g_settings.gravity)
        InstallGravityDeviceHook(device);
    Log("B2.3: watching the persistent head/body blood textures and what writes into them (read-only)");
}

void ReportWatcher()
{
    ReportGravityDraws();

    const int simulations = Used(g_simulationCount, _countof(g_simulations));
    if (!simulations)
        Log("B2: blood SIMULATION step: NEVER ran this session");
    for (int i = 0; i < simulations; ++i)
        if (GameShader* shader = g_simulations[i].shader)
            Log("B2: blood SIMULATION %s ran %ld time(s), from %.1f s to %.1f s", shader->name, g_simulations[i].runs, g_simulations[i].first, g_simulations[i].last);

    Log("B2: %ld pipelines, %ld recognised; %ld working map(s) made; %ld draw(s) into blood textures by other passes",
        g_pipelinesSeen, g_pipelinesKnown, g_workingMaps, g_strangerDraws);
    for (int i = 0; i < g_shaderCount; ++i)
        if (g_shaders[i].pipelines)
            Log("B2:   %-14s in %ld pipeline(s)", g_shaders[i].name, g_shaders[i].pipelines);

    for (int i = 0; i < Used(g_bloodCount, kMaxBloodTextures); ++i)
    {
        const BloodTexture& t = g_blood[i];
        Log("B2: wrestler %d %s (made %.1f s): views SRV %ld RTV %ld UAV %ld | draws into it %ld, copies into it %ld",
            t.wrestler, PartName(t), t.madeAt, t.srv, t.rtv, t.uav, t.draws, t.copies);
    }
    for (int i = 0; i < Used(g_painterCount, _countof(g_painters)); ++i)
        if (g_painters[i].texture)
            Log("B2:   %-14s -> wrestler %d %s mip %u : %ld draw(s)", g_painters[i].shader->name, g_painters[i].texture->wrestler,
                PartName(*g_painters[i].texture), g_painters[i].mip, g_painters[i].draws);
}
