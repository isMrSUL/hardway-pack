// A tiny stand-in for the game, to test the plugin without the game.
//
//   test_game.exe <plugin folder> <folder with the compiled test shaders> <output folder> [options]
//     --frames N   --warp (software GPU)   --debug (print Direct3D's complaints)   --menu   --record
//
// It loads <plugin folder>\hardway.asi and does what the game does: makes blood textures, paints wounds,
// draws a "wrestler", clothes and a ring mat, and shows the picture. Clock and keys that the plugin sees are
// under the test's control, so two runs do the same thing. What comes out is saved for run_tests.py.
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <dxgi1_4.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static ID3D12Device* g_device;

// With --debug: what Direct3D's own checker had to say.
static void PrintComplaints()
{
    ID3D12InfoQueue* q = nullptr;
    if (!g_device || FAILED(g_device->QueryInterface(IID_PPV_ARGS(&q))))
        return;
    const UINT64 n = q->GetNumStoredMessages();
    int errors = 0;
    for (UINT64 i = 0; i < n; ++i)
    {
        SIZE_T size = 0;
        q->GetMessage(i, nullptr, &size);
        std::vector<uint8_t> m(size);
        q->GetMessage(i, (D3D12_MESSAGE*)m.data(), &size);
        const auto* message = (D3D12_MESSAGE*)m.data();
        if (message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR && ++errors <= 40)
            printf("  %s\n", message->pDescription);
    }
    printf("Direct3D reported %d error(s)\n", errors);
}

static void Check(HRESULT hr, const char* what)
{
    if (SUCCEEDED(hr))
        return;
    PrintComplaints();
    printf("FAILED: %s (0x%08lX)\n", what, hr);
    fflush(stdout);
    ExitProcess(1);
}

// ------------------------------------------------------------------ the world as the plugin sees it

static volatile LONGLONG g_clock = 10'000'000;      // microseconds
static volatile LONG g_f4, g_f6;
static HANDLE g_reportNow;
static volatile LONG g_reports;
static HWND g_window;

static BOOL WINAPI FakeCounter(LARGE_INTEGER* v) { v->QuadPart = g_clock; return TRUE; }
static BOOL WINAPI FakeFrequency(LARGE_INTEGER* v) { v->QuadPart = 1'000'000; return TRUE; }
static DWORD WINAPI FakeTicks() { return (DWORD)(g_clock / 1000); }
static BOOL WINAPI FakeBeep(DWORD, DWORD) { return TRUE; }
static SHORT WINAPI FakeKey(int key) { return (key == VK_F4 && g_f4) || (key == VK_F6 && g_f6) ? (SHORT)0x8000 : 0; }
static HWND WINAPI FakeForeground() { return g_window; }
static BOOL WINAPI FakeCursor(POINT* p) { *p = { 300, 200 }; return ClientToScreen(g_window, p); }
static void WINAPI FakeSleep(DWORD ms)
{
    if (ms < 1000) { Sleep(ms); return; }
    if (InterlockedIncrement(&g_reports) == 1)      // "write a report every ... seconds": when we say so
        WaitForSingleObject(g_reportNow, INFINITE);
    else
        Sleep(INFINITE);
}

static void ReplaceImport(HMODULE module, const char* name, void* replacement)
{
    auto* base = (uint8_t*)module;
    auto* nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (auto* d = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress); d->Name; ++d)
    {
        auto* names = (IMAGE_THUNK_DATA*)(base + d->OriginalFirstThunk);
        auto* slots = (IMAGE_THUNK_DATA*)(base + d->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots)
        {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal) || strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(base + names->u1.AddressOfData))->Name, name))
                continue;
            DWORD old;
            VirtualProtect(slots, 8, PAGE_READWRITE, &old);
            slots->u1.Function = (ULONGLONG)replacement;
            VirtualProtect(slots, 8, old, &old);
        }
    }
}

// ------------------------------------------------------------------------------------ Direct3D helpers

static ID3D12CommandQueue* g_queue;
static ID3D12CommandAllocator* g_allocator;
static ID3D12GraphicsCommandList* g_list;
static ID3D12Fence* g_fence;
static UINT64 g_fenceValue;

static std::string g_shaderFolder, g_out;

static std::vector<uint8_t> ReadAll(const std::string& path)
{
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f) { printf("FAILED: cannot open %s\n", path.c_str()); ExitProcess(1); }
    std::vector<uint8_t> data;
    uint8_t part[65536];
    for (size_t n; (n = fread(part, 1, sizeof(part), f)) != 0;)
        data.insert(data.end(), part, part + n);
    fclose(f);
    return data;
}
static void WriteAll(const std::string& name, const void* data, size_t size)
{
    FILE* f = nullptr;
    fopen_s(&f, (g_out + "\\" + name).c_str(), "wb");
    fwrite(data, 1, size, f);
    fclose(f);
}

static ID3D12Resource* Make(D3D12_HEAP_TYPE type, const D3D12_RESOURCE_DESC& d, D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES h = { type };
    ID3D12Resource* r = nullptr;
    Check(g_device->CreateCommittedResource(&h, D3D12_HEAP_FLAG_NONE, &d, state, nullptr, IID_PPV_ARGS(&r)), "CreateCommittedResource");
    return r;
}
static D3D12_RESOURCE_DESC Buffer(UINT64 size, D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE)
{
    return { D3D12_RESOURCE_DIMENSION_BUFFER, 0, size, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 }, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, flags };
}
static D3D12_RESOURCE_DESC Texture(DXGI_FORMAT format, UINT64 w, UINT h, UINT16 mips, D3D12_RESOURCE_FLAGS flags)
{
    return { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, w, h, 1, mips, format, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, flags };
}
static void Barrier(ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b, UINT sub = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES)
{
    D3D12_RESOURCE_BARRIER x = {};
    x.Transition = { r, sub, a, b };
    g_list->ResourceBarrier(1, &x);
}
static void WaitForGpu()
{
    Check(g_queue->Signal(g_fence, ++g_fenceValue), "Signal");
    HANDLE e = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    g_fence->SetEventOnCompletion(g_fenceValue, e);
    WaitForSingleObject(e, INFINITE);
    CloseHandle(e);
    Check(g_device->GetDeviceRemovedReason(), "the GPU device was lost");
}
static void Begin()
{
    Check(g_allocator->Reset(), "allocator Reset");
    Check(g_list->Reset(g_allocator, nullptr), "list Reset");
}
static void Run()
{
    Check(g_list->Close(), "list Close");
    ID3D12CommandList* l[] = { g_list };
    g_queue->ExecuteCommandLists(1, l);
}

static void SaveTexture(ID3D12Resource* t, D3D12_RESOURCE_STATES state, const std::string& name)
{
    const D3D12_RESOURCE_DESC d = t->GetDesc();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT f = {};
    UINT64 rowBytes = 0, total = 0;
    g_device->GetCopyableFootprints(&d, 0, 1, 0, &f, nullptr, &rowBytes, &total);
    ID3D12Resource* back = Make(D3D12_HEAP_TYPE_READBACK, Buffer(total), D3D12_RESOURCE_STATE_COPY_DEST);
    Begin();
    if (state != D3D12_RESOURCE_STATE_COPY_SOURCE) Barrier(t, state, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION to = { back, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT }, from = { t, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
    to.PlacedFootprint = f;
    from.SubresourceIndex = 0;
    g_list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    if (state != D3D12_RESOURCE_STATE_COPY_SOURCE) Barrier(t, D3D12_RESOURCE_STATE_COPY_SOURCE, state);
    Run();
    WaitForGpu();
    uint8_t* m = nullptr;
    Check(back->Map(0, nullptr, (void**)&m), "Map");
    std::vector<uint8_t> tight;
    for (UINT y = 0; y < d.Height; ++y)
        tight.insert(tight.end(), m + y * f.Footprint.RowPitch, m + y * f.Footprint.RowPitch + rowBytes);
    back->Unmap(0, nullptr);
    back->Release();
    WriteAll(name + "_" + std::to_string(d.Width) + "x" + std::to_string(d.Height) + "_f" + std::to_string(d.Format) + ".raw", tight.data(), tight.size());
}
static void SaveBuffer(ID3D12Resource* b, UINT64 size, const std::string& name)
{
    ID3D12Resource* back = Make(D3D12_HEAP_TYPE_READBACK, Buffer(size), D3D12_RESOURCE_STATE_COPY_DEST);
    Begin();
    Barrier(b, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    g_list->CopyBufferRegion(back, 0, b, 0, size);
    Barrier(b, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    Run();
    WaitForGpu();
    void* m = nullptr;
    Check(back->Map(0, nullptr, &m), "Map");
    WriteAll(name + ".raw", m, (size_t)size);
    back->Unmap(0, nullptr);
    back->Release();
}

// ------------------------------------------------------------------------------------------- the "game"

static ID3D12RootSignature* g_root;
static ID3D12PipelineState* DrawPipeline(const char* pixel, DXGI_FORMAT target, bool blend, bool stream)
{
    static std::vector<uint8_t> vs = ReadAll(g_shaderFolder + "\\vsFull.dxil");
    std::vector<uint8_t> ps = ReadAll(g_shaderFolder + "\\" + pixel + ".dxil");
    D3D12_BLEND_DESC b = {};
    b.RenderTarget[0].RenderTargetWriteMask = 15;
    if (blend)
        b.RenderTarget[0] = { TRUE, FALSE, D3D12_BLEND_ONE, D3D12_BLEND_ONE, D3D12_BLEND_OP_MAX, D3D12_BLEND_ONE, D3D12_BLEND_ONE, D3D12_BLEND_OP_MAX, D3D12_LOGIC_OP_NOOP, 15 };
    const D3D12_RASTERIZER_DESC r = { D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE };
    ID3D12PipelineState* p = nullptr;
    if (stream)
    {
        // The newer interface, as the game uses it: parts, each with its type in front, 8-byte aligned.
        struct alignas(8) Root { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE; ID3D12RootSignature* v; };
        struct alignas(8) Vs { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS; D3D12_SHADER_BYTECODE v; };
        struct alignas(8) Ps { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS; D3D12_SHADER_BYTECODE v; };
        struct alignas(8) Ra { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER; D3D12_RASTERIZER_DESC v; };
        struct alignas(8) Ds { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL; D3D12_DEPTH_STENCIL_DESC v; };
        struct alignas(8) Tp { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY; D3D12_PRIMITIVE_TOPOLOGY_TYPE v; };
        struct alignas(8) Rt { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS; D3D12_RT_FORMAT_ARRAY v; };
        struct { Root root; Vs vs; Ps ps; Ra ra; Ds ds; Tp tp; Rt rt; } s = {};
        s.root.v = g_root; s.vs.v = { vs.data(), vs.size() }; s.ps.v = { ps.data(), ps.size() }; s.ra.v = r;
        s.tp.v = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; s.rt.v.NumRenderTargets = 1; s.rt.v.RTFormats[0] = target;
        const D3D12_PIPELINE_STATE_STREAM_DESC d = { sizeof(s), &s };
        ID3D12Device2* d2 = nullptr;
        Check(g_device->QueryInterface(IID_PPV_ARGS(&d2)), "ID3D12Device2");
        Check(d2->CreatePipelineState(&d, IID_PPV_ARGS(&p)), pixel);
        d2->Release();
        return p;
    }
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = {};
    d.pRootSignature = g_root;
    d.VS = { vs.data(), vs.size() };
    d.PS = { ps.data(), ps.size() };
    d.BlendState = b;
    d.SampleMask = ~0u;
    d.RasterizerState = r;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1;
    d.RTVFormats[0] = target;
    d.SampleDesc.Count = 1;
    Check(g_device->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&p)), pixel);
    return p;
}
static ID3D12PipelineState* ComputePipeline(const char* name)
{
    std::vector<uint8_t> cs = ReadAll(g_shaderFolder + "\\" + name + ".dxil");
    D3D12_COMPUTE_PIPELINE_STATE_DESC d = { g_root, { cs.data(), cs.size() } };
    ID3D12PipelineState* p = nullptr;
    Check(g_device->CreateComputePipelineState(&d, IID_PPV_ARGS(&p)), name);
    return p;
}

struct DrawConstants { float x, y, radius, amount; UINT slot, value, frame, pad; };
struct BloodMap { ID3D12Resource* texture; D3D12_CPU_DESCRIPTOR_HANDLE rtv; UINT w, h; };

int main(int argc, char** argv)
{
    if (argc < 4) { printf("test_game <plugin folder> <shader folder> <output folder> [options]\n"); return 2; }
    const std::string pluginFolder = argv[1];
    g_shaderFolder = argv[2];
    g_out = argv[3];
    int frames = 200;
    bool warp = false, debug = false, menu = false, record = false;
    for (int i = 4; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--frames") frames = atoi(argv[++i]);
        warp |= a == "--warp"; debug |= a == "--debug"; menu |= a == "--menu"; record |= a == "--record";
    }

    if (debug)
    {
        ID3D12Debug* d = nullptr;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&d)))) { d->EnableDebugLayer(); d->Release(); }
        else printf("NOTE: no Direct3D debug layer on this PC\n");
    }

    // ---- load the plugin and wait until it has hooked everything
    g_reportNow = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    LoadLibraryA("d3d12.dll");
    HMODULE plugin = LoadLibraryA((pluginFolder + "\\hardway.asi").c_str());
    if (!plugin) { printf("FAILED: plugin did not load (%lu)\n", GetLastError()); return 1; }
    ReplaceImport(plugin, "QueryPerformanceCounter", (void*)FakeCounter);
    ReplaceImport(plugin, "QueryPerformanceFrequency", (void*)FakeFrequency);
    ReplaceImport(plugin, "GetTickCount", (void*)FakeTicks);
    ReplaceImport(plugin, "Sleep", (void*)FakeSleep);
    ReplaceImport(plugin, "Beep", (void*)FakeBeep);
    ReplaceImport(plugin, "GetAsyncKeyState", (void*)FakeKey);
    ReplaceImport(plugin, "GetForegroundWindow", (void*)FakeForeground);
    ReplaceImport(plugin, "GetCursorPos", (void*)FakeCursor);
    for (int i = 0; g_reports == 0; ++i)
    {
        Sleep(20);
        if (i == 1000) { printf("FAILED: the plugin never started watching\n"); ExitProcess(1); }
    }

    // ---- device, window, swap chain
    IDXGIFactory4* factory = nullptr;
    Check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)), "CreateDXGIFactory1");
    IDXGIAdapter* adapter = nullptr;
    if (warp) Check(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)), "EnumWarpAdapter");
    Check(D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&g_device)), "D3D12CreateDevice");
    const D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT };
    Check(g_device->CreateCommandQueue(&qd, IID_PPV_ARGS(&g_queue)), "CreateCommandQueue");
    Check(g_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_allocator)), "allocator");
    Check(g_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocator, nullptr, IID_PPV_ARGS(&g_list)), "list");
    g_list->Close();
    Check(g_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence)), "fence");

    const UINT kW = 1280, kH = 720;
    g_window = CreateWindowExA(WS_EX_NOACTIVATE, "STATIC", "Hardway test game", WS_POPUP, 0, 0, kW, kH, nullptr, nullptr, nullptr, nullptr);
    DXGI_SWAP_CHAIN_DESC1 sd = {};
    sd.Width = kW; sd.Height = kH; sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount = 2; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    IDXGISwapChain1* sc1 = nullptr;
    Check(factory->CreateSwapChainForHwnd(g_queue, g_window, &sd, nullptr, nullptr, &sc1), "swap chain");
    IDXGISwapChain3* swapChain = nullptr;
    Check(sc1->QueryInterface(IID_PPV_ARGS(&swapChain)), "IDXGISwapChain3");

    // ---- root signature: parameter 5 is a table of writable maps, 12 a constant buffer, as in the game
    const D3D12_DESCRIPTOR_RANGE range = { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 129, 0, 0, 0 };
    D3D12_ROOT_PARAMETER rp[13] = {};
    for (auto& p : rp) { p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; p.Constants = { (UINT)(&p - rp) + 20, 0, 1 }; }
    rp[0].Constants = { 0, 0, 8 };
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV; rp[1].Descriptor = { 0, 1 };
    rp[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV; rp[2].Descriptor = { 1, 1 };
    rp[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[5].DescriptorTable = { 1, &range };
    rp[12].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; rp[12].Descriptor = { 1, 0 };
    const D3D12_ROOT_SIGNATURE_DESC rd = { 13, rp };
    ID3DBlob *blob = nullptr, *err = nullptr;
    Check(D3D12SerializeRootSignature(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err), "root signature");
    Check(g_device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&g_root)), "root signature");

    const DXGI_FORMAT rgba8 = DXGI_FORMAT_R8G8B8A8_UNORM;
    ID3D12PipelineState* paint = DrawPipeline("psPaint", rgba8, true, false);
    ID3D12PipelineState* skin = DrawPipeline("psSkin", rgba8, false, true);
    ID3D12PipelineState* camera = DrawPipeline("psCamera", rgba8, false, false);
    ID3D12PipelineState* gear = DrawPipeline("psGear", rgba8, false, true);
    ID3D12PipelineState* mat = DrawPipeline("psMat", rgba8, false, false);
    ID3D12PipelineState* probe = DrawPipeline("psProbe", rgba8, false, false);
    ID3D12PipelineState* sim = ComputePipeline("csSim");
    ID3D12PipelineState* dumpHash = ComputePipeline("csDumpHash");

    // ---- the big descriptor heap; the first 129 descriptors are the test's own table
    const UINT kHeapSize = 200000;
    const D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kHeapSize, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE };
    ID3D12DescriptorHeap* heap = nullptr;
    Check(g_device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&heap)), "big heap");
    const UINT step = g_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    ID3D12Resource* ownMap = Make(D3D12_HEAP_TYPE_DEFAULT, Texture(DXGI_FORMAT_R32G32B32A32_FLOAT, 256, 128, 1, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS), D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12Resource* ownHash = Make(D3D12_HEAP_TYPE_DEFAULT, Buffer(1024, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS), D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    const D3D12_CPU_DESCRIPTOR_HANDLE h0 = heap->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < 128; ++i)
        g_device->CreateUnorderedAccessView(ownMap, nullptr, nullptr, { h0.ptr + i * step });
    D3D12_UNORDERED_ACCESS_VIEW_DESC raw = { DXGI_FORMAT_R32_TYPELESS, D3D12_UAV_DIMENSION_BUFFER };
    raw.Buffer = { 0, 256, 0, 0, D3D12_BUFFER_UAV_FLAG_RAW };
    g_device->CreateUnorderedAccessView(ownHash, nullptr, &raw, { h0.ptr + 128 * step });
    const D3D12_GPU_DESCRIPTOR_HANDLE ownTable = heap->GetGPUDescriptorHandleForHeapStart();
    const D3D12_GPU_DESCRIPTOR_HANDLE pluginTable = { ownTable.ptr + (UINT64)(kHeapSize - 136) * step };

    ID3D12Resource* seen = Make(D3D12_HEAP_TYPE_DEFAULT, Buffer(65536, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS), D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12Resource* cb = Make(D3D12_HEAP_TYPE_UPLOAD, Buffer(256), D3D12_RESOURCE_STATE_GENERIC_READ);
    UINT* cbm = nullptr;
    cb->Map(0, nullptr, (void**)&cbm);
    cbm[0] = 777;                                           // the test's own "mesh number"

    // ---- picture, depth, working map, uploads
    const D3D12_DESCRIPTOR_HEAP_DESC rh = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 64 }, dh = { D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 4 };
    ID3D12DescriptorHeap *rtvs = nullptr, *dsvs = nullptr;
    Check(g_device->CreateDescriptorHeap(&rh, IID_PPV_ARGS(&rtvs)), "rtv heap");
    Check(g_device->CreateDescriptorHeap(&dh, IID_PPV_ARGS(&dsvs)), "dsv heap");
    const UINT rstep = g_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    const auto rtv = [&](UINT i) { return D3D12_CPU_DESCRIPTOR_HANDLE{ rtvs->GetCPUDescriptorHandleForHeapStart().ptr + i * rstep }; };
    ID3D12Resource* back[2] = {};
    for (UINT i = 0; i < 2; ++i)
    {
        Check(swapChain->GetBuffer(i, IID_PPV_ARGS(&back[i])), "back buffer");
        g_device->CreateRenderTargetView(back[i], nullptr, rtv(i));
    }
    ID3D12Resource* depth = Make(D3D12_HEAP_TYPE_DEFAULT, Texture(DXGI_FORMAT_R32_TYPELESS, kW, kH, 1, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL), D3D12_RESOURCE_STATE_DEPTH_WRITE);
    const D3D12_DEPTH_STENCIL_VIEW_DESC dvd = { DXGI_FORMAT_D32_FLOAT, D3D12_DSV_DIMENSION_TEXTURE2D };
    const D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsvs->GetCPUDescriptorHandleForHeapStart();
    g_device->CreateDepthStencilView(depth, &dvd, dsv);
    ID3D12Resource* working = Make(D3D12_HEAP_TYPE_DEFAULT, Texture(rgba8, 256, 256, 1, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS), D3D12_RESOURCE_STATE_COPY_DEST);
    ID3D12Resource* upload = Make(D3D12_HEAP_TYPE_UPLOAD, Buffer(256 * 1024), D3D12_RESOURCE_STATE_GENERIC_READ);
    UINT* um = nullptr;
    upload->Map(0, nullptr, (void**)&um);
    for (UINT i = 0; i < 65536; ++i) um[i] = i * 0x01000193u;

    // ExecuteIndirect: one plain draw
    ID3D12CommandSignature* indirect = nullptr;
    const D3D12_INDIRECT_ARGUMENT_DESC ia = { D3D12_INDIRECT_ARGUMENT_TYPE_DRAW };
    const D3D12_COMMAND_SIGNATURE_DESC cs = { sizeof(D3D12_DRAW_ARGUMENTS), 1, &ia };
    Check(g_device->CreateCommandSignature(&cs, nullptr, IID_PPV_ARGS(&indirect)), "command signature");
    ID3D12Resource* args = Make(D3D12_HEAP_TYPE_UPLOAD, Buffer(256), D3D12_RESOURCE_STATE_GENERIC_READ);
    D3D12_DRAW_ARGUMENTS* am = nullptr;
    args->Map(0, nullptr, (void**)&am);
    *am = { 3, 1, 0, 0 };
    ID3D12Resource* indices = Make(D3D12_HEAP_TYPE_UPLOAD, Buffer(65536), D3D12_RESOURCE_STATE_GENERIC_READ);
    UINT* im = nullptr;
    indices->Map(0, nullptr, (void**)&im);
    for (UINT i = 0; i < 16384; ++i) im[i] = i % 3;
    const D3D12_INDEX_BUFFER_VIEW ibv = { indices->GetGPUVirtualAddress(), 65536, DXGI_FORMAT_R32_UINT };

    // ---- blood textures. Two matches: the second starts half way.
    std::vector<BloodMap> blood;
    UINT nextRtv = 2;
    const auto newMatch = [&]
    {
        blood.clear();
        for (int wrestler = 0; wrestler < 2; ++wrestler)
            for (UINT w : { 512u, 1024u })
            {
                BloodMap m = { Make(D3D12_HEAP_TYPE_DEFAULT, Texture(rgba8, w, 512, w == 512 ? 8 : 9, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET), D3D12_RESOURCE_STATE_RENDER_TARGET), rtv(nextRtv++), w, 512 };
                const D3D12_RENDER_TARGET_VIEW_DESC v = { rgba8, D3D12_RTV_DIMENSION_TEXTURE2D };
                g_device->CreateRenderTargetView(m.texture, &v, m.rtv);
                blood.push_back(m);
            }
    };
    newMatch();
    printf("blood texture order in memory:");
    for (auto& a : blood) { int rank = 0; for (auto& b : blood) rank += b.texture < a.texture; printf(" %d", rank); }
    printf("\n");

    const auto constants = [&](const DrawConstants& c) { g_list->SetGraphicsRoot32BitConstants(0, 8, &c, 0); };
    const auto area = [&](float w, float h)
    {
        const D3D12_VIEWPORT v = { 0, 0, w, h, 0, 1 };
        const D3D12_RECT s = { 0, 0, (LONG)w, (LONG)h };
        g_list->RSSetViewports(1, &v);
        g_list->RSSetScissorRects(1, &s);
    };

    const auto psr = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, rt = D3D12_RESOURCE_STATE_RENDER_TARGET;
    const int secondMatch = frames * 6 / 10;
    for (int frame = 0; frame < frames; ++frame)
    {
        g_clock += 50'000;                                  // 20 pictures per second; the plugin ticks at every second one
        if (frame == secondMatch)
        {
            for (size_t i = 0; i < blood.size(); ++i)
                SaveTexture(blood[i].texture, psr, "match1_blood" + std::to_string(i));
            g_clock += 8'000'000;
            newMatch();                                     // (the old textures are deliberately not released)
        }
        if (record && (frame == 20 || frame == 90))
        {
            g_f6 = 1; Sleep(150); g_f6 = 0; Sleep(150);
        }
        g_f4 = menu && frame == 60;

        const int f = frame >= secondMatch ? frame - secondMatch : frame;
        const UINT bb = swapChain->GetCurrentBackBufferIndex();
        Begin();
        g_list->SetDescriptorHeaps(1, &heap);
        g_list->SetGraphicsRootSignature(g_root);
        g_list->SetGraphicsRootUnorderedAccessView(1, seen->GetGPUVirtualAddress());
        g_list->SetGraphicsRootDescriptorTable(5, ownTable);
        g_list->SetGraphicsRootConstantBufferView(12, cb->GetGPUVirtualAddress());
        g_list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_list->IASetIndexBuffer(&ibv);

        // the game's blood simulation and an upload into its working map
        if (frame % 10 == 0)
        {
            g_list->SetComputeRootSignature(g_root);
            g_list->SetPipelineState(sim);
            g_list->Dispatch(1, 1, 1);
            D3D12_TEXTURE_COPY_LOCATION to = { working, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX }, from = { upload, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
            to.SubresourceIndex = 0;
            from.PlacedFootprint = { 0, { rgba8, 256, 256, 1, 1024 } };
            const D3D12_BOX box = { 8, 16, 0, 72, 48, 1 };
            g_list->CopyTextureRegion(&to, (UINT)frame % 128, 32, 0, &from, &box);
        }

        // new wounds: a few per match, in different places, painted over several frames
        for (size_t i = 0; i < blood.size(); ++i)
        {
            BloodMap& m = blood[i];
            const bool first = f == 0;
            const bool bleeds = f >= 6 && f % 40 >= 6 && f % 40 < 12;
            if (!first && !bleeds)
                continue;
            if (!first)
                Barrier(m.texture, psr, rt);
            if (i % 2) area((float)m.w, (float)m.h);        // sometimes the size is set before the texture is bound
            g_list->OMSetRenderTargets(1, &m.rtv, FALSE, nullptr);
            if (!(i % 2)) area((float)m.w, (float)m.h);
            if (first)
            {
                const float black[4] = {};
                g_list->ClearRenderTargetView(m.rtv, black, 0, nullptr);
            }
            else
            {
                const int wound = f / 40;
                constants({ 0.2f + 0.17f * ((wound * 3 + (int)i) % 5), 0.15f + 0.13f * ((wound + (int)i) % 3), 0.02f + 0.006f * (f % 40 - 6), 0.9f, 0, 0, (UINT)frame });
                g_list->SetPipelineState(i == 3 ? probe : paint);       // the last one uses a shader the plugin does not know
                if (i == 3) constants({ 0, 0, 0, 0, 4000, 200, (UINT)frame });
                g_list->DrawInstanced(3, 1, 0, 0);
                if (i == 3)
                {
                    constants({ 0.4f, 0.3f, 0.04f, 0.9f });
                    g_list->SetPipelineState(paint);
                    g_list->DrawInstanced(3, 1, 0, 0);
                }
            }
            Barrier(m.texture, rt, psr);
        }

        // the picture
        Barrier(back[bb], D3D12_RESOURCE_STATE_PRESENT, rt);
        const D3D12_CPU_DESCRIPTOR_HANDLE target = rtv(bb);
        g_list->OMSetRenderTargets(1, &target, FALSE, &dsv);
        area((float)kW, (float)kH);
        const float grey[4] = { 0.4f, 0.4f, 0.4f, 1 };
        g_list->ClearRenderTargetView(target, grey, 0, nullptr);
        const D3D12_RECT left = { 0, 0, 640, 720 };
        g_list->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
        g_list->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 0.2f, 0, 1, &left);   // something close on the left

        const auto uavBarrier = [&] { D3D12_RESOURCE_BARRIER b = {}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV; g_list->ResourceBarrier(1, &b); };
        area(256, 128);
        constants({ 0, 0, 0, 0, 0, 0, (UINT)frame });
        g_list->SetPipelineState(skin);
        g_list->DrawInstanced(3, 1, 0, 0);
        uavBarrier();
        g_list->SetPipelineState(camera);
        g_list->DrawInstanced(3, 1, 0, 0);
        uavBarrier();

        UINT slot = 1;
        for (UINT n = 0; n < 6; ++n)                        // clothes, each followed by an ordinary draw
        {
            constants({ 0, 0, 0, 0, slot++, 0, (UINT)frame });
            g_list->SetPipelineState(gear);
            if (n % 2) g_list->DrawIndexedInstanced(3 * (n + 1), 1, 3 * n * 7, 0, 0);
            else       g_list->DrawInstanced(3 * (n + 1), 1, 3 * n, 0);
            constants({ 0, 0, 0, 0, slot++, n, (UINT)frame });
            g_list->SetPipelineState(probe);
            g_list->DrawInstanced(3, 1, 0, 0);
        }
        constants({ 0, 0, 0, 0, slot++, 0, (UINT)frame });
        g_list->SetPipelineState(mat);
        g_list->DrawInstanced(3, 1, 0, 0);
        constants({ 0, 0, 0, 0, slot++, 0, (UINT)frame });
        g_list->ExecuteIndirect(indirect, 1, args, 0, nullptr, 0);
        g_list->SetPipelineState(probe);
        constants({ 0, 0, 0, 0, slot++, 9, (UINT)frame });
        g_list->DrawInstanced(3, 1, 0, 0);

        Barrier(depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_DEPTH_READ);
        Barrier(back[bb], rt, D3D12_RESOURCE_STATE_PRESENT);
        Run();
        WaitForGpu();
        Begin();
        Barrier(depth, D3D12_RESOURCE_STATE_DEPTH_READ, D3D12_RESOURCE_STATE_DEPTH_WRITE);
        Run();
        Check(swapChain->Present(0, 0), "Present");
        WaitForGpu();
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        if (frame == secondMatch - 1 || frame == frames - 1)
            SaveTexture(back[bb], D3D12_RESOURCE_STATE_PRESENT, frame == frames - 1 ? "screen2" : "screen1");
    }

    // ---- save everything
    for (size_t i = 0; i < blood.size(); ++i)
        SaveTexture(blood[i].texture, psr, "match2_blood" + std::to_string(i));
    SaveBuffer(seen, 65536, "seen");
    SaveTexture(ownMap, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, "own_map");
    const std::string log = pluginFolder + "\\hardway.log";
    const std::vector<uint8_t> sofar = ReadAll(log);
    if (std::string(sofar.begin(), sofar.end()).find("gear hash ready") != std::string::npos)
    {
        const UINT64 hashBytes = 0x2080020;
        ID3D12Resource* copy = Make(D3D12_HEAP_TYPE_DEFAULT, Buffer(hashBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS), D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        Begin();
        g_list->SetDescriptorHeaps(1, &heap);
        g_list->SetComputeRootSignature(g_root);
        g_list->SetPipelineState(dumpHash);
        g_list->SetComputeRootUnorderedAccessView(2, copy->GetGPUVirtualAddress());
        g_list->SetComputeRootDescriptorTable(5, pluginTable);
        g_list->Dispatch(65536 / 64, (UINT)(hashBytes / 4 / 65536 + 1), 1);
        Run();
        WaitForGpu();
        SaveBuffer(copy, hashBytes, "gear_hash");
    }

    SetEvent(g_reportNow);                                  // "a minute has passed": the plugin writes its report
    for (int i = 0; i < 250; ++i)
    {
        Sleep(20);
        const std::vector<uint8_t> now = ReadAll(log);
        if (std::string(now.begin(), now.end()).find("distinct shape(s) seen") != std::string::npos) break;
    }
    Sleep(200);

    if (debug)
        PrintComplaints();
    printf("OK\n");
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), 0);               // like closing the game: no clean-up of hooked objects
}
