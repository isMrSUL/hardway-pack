// How the plugin gets between the game and Direct3D 12.
//
// Every Direct3D object starts with a pointer to a table of functions (its "vtable"), and all objects of
// the same kind share one table. So we make a device, a command list and a queue of our own, find the
// tables through them, and swap single entries for our functions. From then on the game's calls reach us
// first; each of our functions passes the call on to the original.
#pragma once
#include "common.h"

// Replaces entry number `slot` in the function table of `object`; `original` receives the old function.
template <typename Function>
bool Hook(void* object, int slot, Function replacement, Function* original, const char* name)
{
    bool HookSlot(void*, int, void*, void**, const char*);
    return HookSlot(object, slot, (void*)replacement, (void**)original, name);
}

bool InstallHooks();

// While one of these lives, hooks on this thread know the calls are the plugin's own and leave them alone.
struct OurOwnCalls
{
    OurOwnCalls() : m_before(s_active) { s_active = true; }
    ~OurOwnCalls() { s_active = m_before; }
    static bool Active() { return s_active; }
private:
    bool m_before;
    static thread_local bool s_active;
};

// Positions in the function tables (they come from the order of the methods in d3d12.h / dxgi.h).
namespace DeviceSlot
{
    enum
    {
        CreateGraphicsPipelineState = 10, CreateComputePipelineState = 11, CreateDescriptorHeap = 14,
        CreateShaderResourceView = 18, CreateUnorderedAccessView = 19, CreateRenderTargetView = 20,
        CreateDepthStencilView = 21, CreateCommittedResource = 27, CreatePlacedResource = 29,
        CreatePipelineState = 47,   // ID3D12Device2
    };
}
namespace ListSlot
{
    enum
    {
        Reset = 10, DrawInstanced = 12, DrawIndexedInstanced = 13, Dispatch = 14, CopyTextureRegion = 16,
        CopyResource = 17, RSSetViewports = 21, RSSetScissorRects = 22, SetPipelineState = 25,
        ResourceBarrier = 26, SetDescriptorHeaps = 28, SetGraphicsRootSignature = 30,
        SetGraphicsRootDescriptorTable = 32, SetGraphicsRootConstantBufferView = 38,
        OMSetRenderTargets = 46, ExecuteIndirect = 59,
    };
}
namespace QueueSlot { enum { ExecuteCommandLists = 10 }; }
namespace SwapChainSlot { enum { Present = 8, Present1 = 22 }; }
