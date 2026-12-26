#include "scene_depth.h"
#include "blood_pass.h"
#include "gpu.h"
#include "hooks.h"
#include "log.h"

static void(STDMETHODCALLTYPE* Orig_CreateDepthStencilView)(ID3D12Device*, ID3D12Resource*, const D3D12_DEPTH_STENCIL_VIEW_DESC*, D3D12_CPU_DESCRIPTOR_HANDLE);

// The last 1024 depth views the game made (a ring).
static const long kDepthViews = 1024;
static struct { SIZE_T handle; ID3D12Resource* resource; } g_views[kDepthViews];
static volatile long g_viewCount;

static ID3D12Resource* volatile g_mainDepth;
static ID3D12GraphicsCommandList* volatile g_mainViewLists[64];
static volatile long g_mainViewListCount;

static ID3D12Resource* DepthBehind(SIZE_T handle)
{
    const long count = g_viewCount;
    for (long back = 1; back <= count && back <= kDepthViews; ++back)
    {
        const auto& view = g_views[(count - back) & (kDepthViews - 1)];
        if (view.handle == handle)
            return view.resource;
    }
    return nullptr;
}

static void STDMETHODCALLTYPE Hook_CreateDepthStencilView(ID3D12Device* device, ID3D12Resource* resource, const D3D12_DEPTH_STENCIL_VIEW_DESC* desc, D3D12_CPU_DESCRIPTOR_HANDLE handle)
{
    Orig_CreateDepthStencilView(device, resource, desc, handle);
    auto& view = g_views[(CountUp(g_viewCount) - 1) & (kDepthViews - 1)];
    view.handle = handle.ptr;
    view.resource = resource;
}

void InstallSceneDepthHook(ID3D12Device* device)
{
    Hook(device, DeviceSlot::CreateDepthStencilView, Hook_CreateDepthStencilView, &Orig_CreateDepthStencilView, "CreateDepthStencilView");
}

// Wrestlers are drawn into shadow maps and mirrors too; the main view is the wide one that shaders may read.
void SceneDepthCandidate(SIZE_T depthHandle)
{
    static thread_local SIZE_T t_checked;
    if (!depthHandle || depthHandle == t_checked)
        return;
    t_checked = depthHandle;

    ID3D12Resource* resource = DepthBehind(depthHandle);
    if (!resource || resource == g_mainDepth)
        return;
    const D3D12_RESOURCE_DESC d = resource->GetDesc();
    if (d.Width < 1000 || (d.Flags & D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE))
        return;
    resource->AddRef();
    g_mainDepth = resource;
    Log("B6: the main view's depth buffer: %llu x %u, format %u", d.Width, d.Height, d.Format);
}

void SceneDepthBound(ID3D12GraphicsCommandList* list, SIZE_T depthHandle)
{
    ID3D12Resource* mainDepth = g_mainDepth;
    if (!mainDepth)
        return;

    static thread_local SIZE_T t_handle;
    static thread_local ID3D12Resource* t_mainDepth;
    static thread_local bool t_isMain;
    if (depthHandle != t_handle || mainDepth != t_mainDepth)
    {
        t_handle = depthHandle;
        t_mainDepth = mainDepth;
        t_isMain = DepthBehind(depthHandle) == mainDepth;
    }
    if (!t_isMain)
        return;
    for (ID3D12GraphicsCommandList* known : g_mainViewLists)
        if (known == list)
            return;
    g_mainViewLists[(CountUp(g_mainViewListCount) - 1) & 63] = list;
}

bool DrewTheMainView(ID3D12CommandList* list)
{
    for (auto& entry : g_mainViewLists)
        if (entry == list)
            return InterlockedCompareExchangePointer((void* volatile*)&entry, nullptr, list) == list;
    return false;
}

ID3D12Resource* MainDepth() { return g_mainDepth; }

// ------------------------------------------------------------------------------------------ copying it

// The game keeps changing its depth buffer, so the drops test against a copy taken right after the main
// view was drawn. Everything here runs under the lock of blood_pass.cpp.
static const int kFrames = 4;
static ID3D12Resource* g_depthInUse;            // the depth buffer whose state we know
static D3D12_RESOURCE_STATES g_depthState;
static ID3D12Resource* g_copy;
static bool g_copyReady;
static long g_copies;
static ID3D12CommandAllocator* g_allocators[kFrames];
static ID3D12GraphicsCommandList* g_list;
static ID3D12Fence* g_fence;
static UINT64 g_fenceValues[kFrames], g_nextFence = 1;
static int g_frame;

ID3D12Resource* SceneDepthCopy() { return g_copyReady ? g_copy : nullptr; }
long SceneDepthCopies() { return g_copies; }

void NoteMainDepthState(D3D12_RESOURCE_STATES state)
{
    g_depthInUse = g_mainDepth;
    g_depthState = state;
}

void CopySceneDepth(ID3D12CommandQueue* queue)
{
    ID3D12Resource* depth = g_depthInUse;
    ID3D12Device* device = GameDevice();
    if (!depth || depth != g_mainDepth || !device)
        return;

    const D3D12_RESOURCE_DESC source = depth->GetDesc();
    if (g_copy)
    {
        const D3D12_RESOURCE_DESC d = g_copy->GetDesc();
        if (d.Width != source.Width || d.Height != source.Height)
        {
            // The resolution changed. The GPU may still be reading the old copy, so it is left alone.
            g_copy = nullptr;
            g_copyReady = false;
        }
    }
    if (!g_copy)
    {
        const D3D12_RESOURCE_DESC d = TextureDesc(DXGI_FORMAT_R32_TYPELESS, source.Width, source.Height, D3D12_RESOURCE_FLAG_NONE);
        g_copy = CreateResource(device, D3D12_HEAP_TYPE_DEFAULT, d, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr);
        if (!g_copy)
            return;
    }
    if (!g_list)
    {
        for (auto& allocator : g_allocators)
            if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))))
                return;
        if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocators[0], nullptr, IID_PPV_ARGS(&g_list))))
            return;
        g_list->Close();
        if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence))))
            return;
    }

    const int frame = g_frame;
    if (g_fence->GetCompletedValue() < g_fenceValues[frame])
        return;                                                 // the GPU is behind; skip this one
    g_frame = (frame + 1) % kFrames;

    HRESULT hr;
    {
        OurOwnCalls guard;
        g_allocators[frame]->Reset();
        g_list->Reset(g_allocators[frame], nullptr);
        const D3D12_RESOURCE_STATES before = g_depthState;
        Transition(g_list, depth, before, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES);
        Transition(g_list, g_copy, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
        const D3D12_TEXTURE_COPY_LOCATION to = Subresource0(g_copy), from = Subresource0(depth);
        g_list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
        Transition(g_list, g_copy, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        Transition(g_list, depth, D3D12_RESOURCE_STATE_COPY_SOURCE, before, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES);
        hr = g_list->Close();
    }
    if (FAILED(hr))
    {
        if (CountPassError() <= 5)
            Log("B6: closing the depth copy list failed 0x%08lX", hr);
        return;
    }
    Submit(queue, g_list, g_fence, g_fenceValues[frame], g_nextFence);
    g_copyReady = true;
    if (g_copies++ == 0)
        Log("B6: first copy of the scene depth (%llu x %u, game state 0x%X)", source.Width, source.Height, g_depthState);
}
