#include "gravity.h"
#include "gpu.h"
#include "hooks.h"
#include "log.h"
#include "scene_depth.h"
#include "settings.h"
#include "shaders.h"
#include "watcher.h"

static HRESULT(STDMETHODCALLTYPE* Orig_CreateDescriptorHeap)(ID3D12Device*, const D3D12_DESCRIPTOR_HEAP_DESC*, REFIID, void**);
static void(STDMETHODCALLTYPE* Orig_SetDescriptorHeaps)(ID3D12GraphicsCommandList*, UINT, ID3D12DescriptorHeap* const*);
static void(STDMETHODCALLTYPE* Orig_SetGraphicsRootSignature)(ID3D12GraphicsCommandList*, ID3D12RootSignature*);
static void(STDMETHODCALLTYPE* Orig_SetGraphicsRootDescriptorTable)(ID3D12GraphicsCommandList*, UINT, D3D12_GPU_DESCRIPTOR_HANDLE);
static void(STDMETHODCALLTYPE* Orig_SetGraphicsRootConstantBufferView)(ID3D12GraphicsCommandList*, UINT, D3D12_GPU_VIRTUAL_ADDRESS);

// The two root parameters of the game that we borrow for the length of a draw.
static const UINT kGameTableParameter = 5;
static const UINT kGameConstantsParameter = 12;

// Our corner of the game's heap.
static const UINT kGameHeapAtLeast = 100000;    // the game's real heap is far bigger than any other
static const UINT kOurDescriptors = 136;        // counted from the end of the heap; 129 are used
static const UINT kGravityAt = 0, kPositionAt = 64, kGearHashAt = 128;

static const UINT kMapWidth = 256, kMapHeight = 128;
static const UINT kMeshNumbers = 4096;          // constant buffers of 256 bytes that hold just 1, 2, 3, ...

// ------------------------------------------------------------------------------------- the game's heap

static struct
{
    ID3D12DescriptorHeap* heap;
    UINT count;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu;
    D3D12_GPU_DESCRIPTOR_HANDLE gpu;
} g_gameHeap;

static volatile long g_setupTried;
static bool g_failed;

static void UseGameHeap(ID3D12Device* device, ID3D12DescriptorHeap* heap, UINT count)
{
    g_gameHeap.cpu = heap->GetCPUDescriptorHandleForHeapStart();
    g_gameHeap.gpu = heap->GetGPUDescriptorHandleForHeapStart();
    g_gameHeap.count = count;
    g_gameHeap.heap = heap;
    if (InterlockedExchange(&g_setupTried, 1) == 0)
    {
        UseGameDevice(device);
        if (!InitGravity())
            Log("B7: gravity / gear hash could NOT be set up at heap creation");
    }
}

static bool IsShaderHeap(const D3D12_DESCRIPTOR_HEAP_DESC& d)
{
    return d.Type == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV && (d.Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
}

static HRESULT STDMETHODCALLTYPE Hook_CreateDescriptorHeap(ID3D12Device* device, const D3D12_DESCRIPTOR_HEAP_DESC* desc, REFIID iid, void** result)
{
    const HRESULT hr = Orig_CreateDescriptorHeap(device, desc, iid, result);
    if (FAILED(hr) || !desc || !result || !*result || !IsShaderHeap(*desc))
        return hr;
    Log("B5: shader-visible CBV/SRV/UAV heap made: %u descriptors", desc->NumDescriptors);
    if (desc->NumDescriptors < kGameHeapAtLeast || desc->NumDescriptors <= g_gameHeap.count)
        return hr;
    ID3D12DescriptorHeap* heap = nullptr;
    if (SUCCEEDED(((IUnknown*)*result)->QueryInterface(IID_PPV_ARGS(&heap))) && heap)
    {
        UseGameHeap(device, heap, desc->NumDescriptors);
        heap->Release();
    }
    return hr;
}

// ---------------------------------------------------------------------- what the game has set on its list

// We must put back exactly what the game had set, so we remember it per thread (one thread = one list).
template <typename T>
struct Remembered
{
    ID3D12GraphicsCommandList* list;
    T value;
    bool known;
    void Set(ID3D12GraphicsCommandList* l, T v) { list = l; value = v; known = true; }
    void Forget(ID3D12GraphicsCommandList* l) { if (list == l) known = false; }
    bool KnownFor(ID3D12GraphicsCommandList* l) const { return list == l && known; }
};
static thread_local Remembered<D3D12_GPU_DESCRIPTOR_HANDLE> t_table;
static thread_local Remembered<D3D12_GPU_VIRTUAL_ADDRESS> t_constants;
static thread_local Remembered<bool> t_usesGameHeap;
static thread_local bool t_constantsChanged;

static void STDMETHODCALLTYPE Hook_SetDescriptorHeaps(ID3D12GraphicsCommandList* list, UINT count, ID3D12DescriptorHeap* const* heaps)
{
    Orig_SetDescriptorHeaps(list, count, heaps);

    // The game may have made its heap before we arrived. Then we meet it here.
    if (!g_gameHeap.heap && heaps)
    {
        for (UINT i = 0; i < count; ++i)
        {
            if (!heaps[i])
                continue;
            const D3D12_DESCRIPTOR_HEAP_DESC d = heaps[i]->GetDesc();
            ID3D12Device* device = nullptr;
            if (IsShaderHeap(d) && d.NumDescriptors >= kGameHeapAtLeast && SUCCEEDED(heaps[i]->GetDevice(IID_PPV_ARGS(&device))) && device)
            {
                Log("B7: the game's big heap found when bound (%u descriptors)", d.NumDescriptors);
                UseGameHeap(device, heaps[i], d.NumDescriptors);
                device->Release();
                break;
            }
        }
    }

    bool found = false;
    for (UINT i = 0; heaps && i < count; ++i)
        found |= heaps[i] && heaps[i] == g_gameHeap.heap;
    t_usesGameHeap.Set(list, found);
}

static void STDMETHODCALLTYPE Hook_SetGraphicsRootSignature(ID3D12GraphicsCommandList* list, ID3D12RootSignature* root)
{
    Orig_SetGraphicsRootSignature(list, root);
    t_table.Forget(list);           // a new root signature clears everything that was set
    t_constants.Forget(list);
}

static void STDMETHODCALLTYPE Hook_SetGraphicsRootDescriptorTable(ID3D12GraphicsCommandList* list, UINT parameter, D3D12_GPU_DESCRIPTOR_HANDLE table)
{
    Orig_SetGraphicsRootDescriptorTable(list, parameter, table);
    if (parameter == kGameTableParameter)
        t_table.Set(list, table);
}

static void STDMETHODCALLTYPE Hook_SetGraphicsRootConstantBufferView(ID3D12GraphicsCommandList* list, UINT parameter, D3D12_GPU_VIRTUAL_ADDRESS address)
{
    Orig_SetGraphicsRootConstantBufferView(list, parameter, address);
    if (parameter == kGameConstantsParameter)
        t_constants.Set(list, address);
}

void InstallGravityListHooks(ID3D12GraphicsCommandList* list)
{
    Hook(list, ListSlot::SetDescriptorHeaps, Hook_SetDescriptorHeaps, &Orig_SetDescriptorHeaps, "SetDescriptorHeaps");
    Hook(list, ListSlot::SetGraphicsRootSignature, Hook_SetGraphicsRootSignature, &Orig_SetGraphicsRootSignature, "SetGraphicsRootSignature");
    Hook(list, ListSlot::SetGraphicsRootDescriptorTable, Hook_SetGraphicsRootDescriptorTable, &Orig_SetGraphicsRootDescriptorTable, "SetGraphicsRootDescriptorTable");
    Hook(list, ListSlot::SetGraphicsRootConstantBufferView, Hook_SetGraphicsRootConstantBufferView, &Orig_SetGraphicsRootConstantBufferView, "SetGraphicsRootConstantBufferView");
}

void InstallGravityDeviceHook(ID3D12Device* device)
{
    Hook(device, DeviceSlot::CreateDescriptorHeap, Hook_CreateDescriptorHeap, &Orig_CreateDescriptorHeap, "CreateDescriptorHeap");
}

// ------------------------------------------------------------------------------- around the game's draws

static D3D12_GPU_DESCRIPTOR_HANDLE g_ourTable;          // 0 until everything is ready
static D3D12_GPU_VIRTUAL_ADDRESS g_meshNumbers;
static volatile long g_drawsHelped, g_tablesRestored, g_otherHeap;
static volatile long g_matDraws, g_matDrawsHelped, g_matIndirect, g_matIndirectHelped;

bool BeginGravityDraw(ID3D12GraphicsCommandList* list, const GameShader& shader, SIZE_T depthHandle, uint32_t meshNumber)
{
    if (!g_ourTable.ptr || !shader.usesGravityMaps)
        return false;
    const bool ringMat = shader.IsRingMat();
    if (ringMat)
        CountUp(g_matDraws);

    // Our table lives in the game's heap; with any other heap bound it would point at nonsense.
    if (t_usesGameHeap.KnownFor(list) && !t_usesGameHeap.value)
    {
        CountUp(g_otherHeap);
        return false;
    }

    SceneDepthCandidate(depthHandle);
    Orig_SetGraphicsRootDescriptorTable(list, kGameTableParameter, g_ourTable);
    t_constantsChanged = false;
    if (shader.isGear && g_meshNumbers && Orig_SetGraphicsRootConstantBufferView)
    {
        Orig_SetGraphicsRootConstantBufferView(list, kGameConstantsParameter, g_meshNumbers + (meshNumber % kMeshNumbers) * 256);
        t_constantsChanged = true;
    }
    CountUp(g_drawsHelped);
    if (ringMat)
        CountUp(g_matDrawsHelped);
    return true;
}

void EndGravityDraw(ID3D12GraphicsCommandList* list)
{
    if (t_table.KnownFor(list))
    {
        Orig_SetGraphicsRootDescriptorTable(list, kGameTableParameter, t_table.value);
        CountUp(g_tablesRestored);
    }
    if (t_constantsChanged && t_constants.KnownFor(list))
        Orig_SetGraphicsRootConstantBufferView(list, kGameConstantsParameter, t_constants.value);
}

void NoteRingMatIndirect(bool gotOurTable)
{
    CountUp(g_matIndirect);
    if (gotOurTable)
        CountUp(g_matIndirectHelped);
}

void ReportGravityDraws()
{
    Log("B5: face/body draws given our gravity table: %ld (game's table put back after %ld); skipped because another heap was bound: %ld",
        g_drawsHelped, g_tablesRestored, g_otherHeap);
    Log("MAT CLOCK: ring-mat draws %ld (got our table %ld); ring-mat ExecuteIndirect %ld (got our table %ld)",
        g_matDraws, g_matDrawsHelped, g_matIndirect, g_matIndirectHelped);
}

// --------------------------------------------------------------------------------- the maps and the hash

struct MapSlot
{
    ID3D12Resource* gravity;
    ID3D12Resource* position;
    bool used;
    bool needsClearing;
};
static MapSlot g_slots[kMapSlots];
static int g_slotsHandedOut;
static D3D12_CPU_DESCRIPTOR_HANDLE g_firstDescriptor;
static LARGE_INTEGER g_readyAt;

static ID3D12Resource* g_gearHash;
static ID3D12RootSignature* g_gearRoot;
static ID3D12PipelineState *g_stampPipeline, *g_newMatchPipeline, *g_markPipeline;
static bool g_newMatch = true;
static long g_clockTicks;

static ID3D12Resource* MakeMap(DXGI_FORMAT format)
{
    const D3D12_CLEAR_VALUE black = { format };
    return CreateResource(GameDevice(), D3D12_HEAP_TYPE_DEFAULT,
        TextureDesc(format, kMapWidth, kMapHeight, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET),
        D3D12_RESOURCE_STATE_UNORDERED_ACCESS, &black);
}

static void PlaceMap(UINT descriptor, ID3D12Resource* map, DXGI_FORMAT format)
{
    const D3D12_UNORDERED_ACCESS_VIEW_DESC view = TextureUav(format);
    GameDevice()->CreateUnorderedAccessView(map, nullptr, &view, Offset(g_firstDescriptor, descriptor, DescriptorStep()));
}

static bool GiveUp(const char* why)
{
    g_failed = true;
    Log("%s", why);
    return false;
}

static void MakeGearPipelines()
{
    ID3D12Device* device = GameDevice();
    const D3D12_ROOT_PARAMETER parameters[] = { RootUav(0) };
    HRESULT hr = CreateRootSignature(device, parameters, 1, &g_gearRoot);
    if (SUCCEEDED(hr))
    {
        OurOwnCalls guard;
        hr = CreateComputePipeline(device, g_gearRoot, SHADER(gear_hash_csStamp), &g_stampPipeline);
        if (SUCCEEDED(hr)) hr = CreateComputePipeline(device, g_gearRoot, SHADER(gear_hash_csGen), &g_newMatchPipeline);
        if (SUCCEEDED(hr)) hr = CreateComputePipeline(device, g_gearRoot, SHADER(gear_hash_csMark), &g_markPipeline);
    }
    if (FAILED(hr))
        Log("B7: the hash clock pipeline was refused 0x%08lX - gear blood will not update", hr);
}

// One small constant buffer per mesh number, each holding only that number (1 to 4096).
static bool MakeMeshNumbers()
{
    ID3D12Resource* buffer = CreateResource(GameDevice(), D3D12_HEAP_TYPE_UPLOAD, BufferDesc(kMeshNumbers * 256), D3D12_RESOURCE_STATE_GENERIC_READ, nullptr);
    uint8_t* memory = nullptr;
    if (!buffer || FAILED(buffer->Map(0, nullptr, (void**)&memory)) || !memory)
        return false;
    memset(memory, 0, kMeshNumbers * 256);
    for (uint32_t i = 0; i < kMeshNumbers; ++i)
        *(uint32_t*)(memory + i * 256) = i + 1;
    buffer->Unmap(0, nullptr);
    g_meshNumbers = buffer->GetGPUVirtualAddress();
    return true;
}

bool InitGravity()
{
    if (g_ourTable.ptr)
        return true;
    if (!g_settings.gravity || g_failed || !g_gameHeap.heap || !GameDevice())
        return false;

    const UINT first = g_gameHeap.count - kOurDescriptors;
    g_firstDescriptor = Offset(g_gameHeap.cpu, first, DescriptorStep());

    // Every descriptor must point at something, so all slots start with the spare maps of slot 0.
    MapSlot& spare = g_slots[0];
    spare.gravity = MakeMap(DXGI_FORMAT_R16G16B16A16_FLOAT);
    if (!spare.gravity)
        return GiveUp("B5: could not make the dummy gravity map - gravity off");
    spare.position = MakeMap(DXGI_FORMAT_R32G32B32A32_FLOAT);
    if (!spare.position)
        return GiveUp("B6: could not make the camera map - gravity off");
    for (UINT i = 0; i < kMapSlots; ++i)
    {
        PlaceMap(kGravityAt + i, spare.gravity, DXGI_FORMAT_R16G16B16A16_FLOAT);
        PlaceMap(kPositionAt + i, spare.position, DXGI_FORMAT_R32G32B32A32_FLOAT);
    }

    g_gearHash = CreateResource(GameDevice(), D3D12_HEAP_TYPE_DEFAULT, BufferDesc(kGearHashBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS),
        D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr);
    if (!g_gearHash)
        return GiveUp("B7: could not make the gear-blood hash - gravity off");
    const D3D12_UNORDERED_ACCESS_VIEW_DESC raw = RawBufferUav(kGearHashBytes / 4);
    GameDevice()->CreateUnorderedAccessView(g_gearHash, nullptr, &raw, Offset(g_firstDescriptor, kGearHashAt, DescriptorStep()));
    MakeGearPipelines();
    if (!MakeMeshNumbers())
        return GiveUp("B7: could not make the gear id buffer - gravity off");

    spare.used = true;
    QueryPerformanceCounter(&g_readyAt);
    g_ourTable = Offset(g_gameHeap.gpu, first, DescriptorStep());      // from here on, draws get our table
    Log("B5: gravity + position maps + gear hash ready - 129 UAVs at the end of the game's heap (descriptors %u..%u of %u)",
        first, g_gameHeap.count - 8, g_gameHeap.count);
    return true;
}

int ClaimMapSlot()
{
    for (int i = 1; i < kMapSlots; ++i)
    {
        MapSlot& slot = g_slots[i];
        if (slot.used)
            continue;
        if (!slot.gravity)
        {
            slot.gravity = MakeMap(DXGI_FORMAT_R16G16B16A16_FLOAT);
            if (!slot.gravity)
                return 0;
            PlaceMap(kGravityAt + i, slot.gravity, DXGI_FORMAT_R16G16B16A16_FLOAT);
        }
        if (!slot.position)
        {
            slot.position = MakeMap(DXGI_FORMAT_R32G32B32A32_FLOAT);
            if (!slot.position)
                return 0;
            PlaceMap(kPositionAt + i, slot.position, DXGI_FORMAT_R32G32B32A32_FLOAT);
        }
        slot.used = true;
        slot.needsClearing = true;
        ++g_slotsHandedOut;
        return i;
    }
    return 0;
}

void FreeMapSlot(int slot) { if (slot > 0) g_slots[slot].used = false; }
ID3D12Resource* GravityMap(int slot) { return slot > 0 ? g_slots[slot].gravity : nullptr; }
ID3D12Resource* PositionMap(int slot) { return slot > 0 ? g_slots[slot].position : g_slots[0].position; }

bool TakeNeedsClearing(int slot)
{
    const bool needed = slot > 0 && g_slots[slot].needsClearing;
    if (needed)
        g_slots[slot].needsClearing = false;
    return needed;
}

bool MapsHaveSettled()
{
    LARGE_INTEGER now, perSecond;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&perSecond);
    return now.QuadPart - g_readyAt.QuadPart >= perSecond.QuadPart;
}

ID3D12Resource* GearHash() { return g_gearHash; }
void NewMatch() { g_newMatch = true; }

void TickGearHash(ID3D12GraphicsCommandList* list)
{
    if (!g_stampPipeline || !g_gearHash)
        return;
    list->SetComputeRootSignature(g_gearRoot);
    list->SetPipelineState(g_stampPipeline);
    list->SetComputeRootUnorderedAccessView(0, g_gearHash->GetGPUVirtualAddress());
    list->Dispatch(1, 1, 1);
    ++g_clockTicks;

    if (g_newMatch && g_newMatchPipeline)
    {
        list->SetPipelineState(g_newMatchPipeline);
        list->Dispatch(1, 1, 1);
        if (g_markPipeline)
        {
            WaitForWrites(list, g_gearHash);
            list->SetPipelineState(g_markPipeline);
            list->Dispatch(1, 1, 1);
        }
        g_newMatch = false;
        Log("B7: a new match - gear stains start clean, ring-mat dirt clock restarts");
    }
}

void ReportGravity()
{
    Log("B5: gravity %s; %ld map slot(s) handed out; B7 gear hash %s, clock ticked %ld time(s)",
        g_ourTable.ptr ? "ON" : g_failed ? "BROKEN (off)" : "never started", (long)g_slotsHandedOut, g_gearHash ? "ready" : "missing", g_clockTicks);
}
