// Short names for the wordy parts of Direct3D 12.
#pragma once
#include "common.h"

// Tells the GPU that a texture will now be used in another way. Does nothing when nothing changes.
inline void Transition(ID3D12GraphicsCommandList* list, ID3D12Resource* resource, D3D12_RESOURCE_STATES before,
    D3D12_RESOURCE_STATES after, UINT subresource = 0)
{
    if (before == after)
        return;
    D3D12_RESOURCE_BARRIER b = {};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = resource;
    b.Transition.Subresource = subresource;
    b.Transition.StateBefore = before;
    b.Transition.StateAfter = after;
    list->ResourceBarrier(1, &b);
}

// "Finish all shader writes before going on." nullptr = to any resource.
inline void WaitForWrites(ID3D12GraphicsCommandList* list, ID3D12Resource* resource)
{
    D3D12_RESOURCE_BARRIER b = {};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    b.UAV.pResource = resource;
    list->ResourceBarrier(1, &b);
}

inline D3D12_RESOURCE_DESC TextureDesc(DXGI_FORMAT format, UINT64 width, UINT height, D3D12_RESOURCE_FLAGS flags)
{
    D3D12_RESOURCE_DESC d = {};
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    d.Width = width;
    d.Height = height;
    d.DepthOrArraySize = 1;
    d.MipLevels = 1;
    d.Format = format;
    d.SampleDesc.Count = 1;
    d.Flags = flags;
    return d;
}

inline D3D12_RESOURCE_DESC BufferDesc(UINT64 bytes, D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE)
{
    D3D12_RESOURCE_DESC d = {};
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    d.Width = bytes;
    d.Height = 1;
    d.DepthOrArraySize = 1;
    d.MipLevels = 1;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    d.Flags = flags;
    return d;
}

// Returns null when it fails.
inline ID3D12Resource* CreateResource(ID3D12Device* device, D3D12_HEAP_TYPE heapType, const D3D12_RESOURCE_DESC& desc,
    D3D12_RESOURCE_STATES state, const D3D12_CLEAR_VALUE* clear)
{
    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = heapType;
    ID3D12Resource* resource = nullptr;
    if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, clear, IID_PPV_ARGS(&resource))))
        return nullptr;
    return resource;
}

inline D3D12_TEXTURE_COPY_LOCATION Subresource0(ID3D12Resource* resource)
{
    D3D12_TEXTURE_COPY_LOCATION l = {};
    l.pResource = resource;
    l.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    return l;
}

inline D3D12_CPU_DESCRIPTOR_HANDLE Offset(D3D12_CPU_DESCRIPTOR_HANDLE h, UINT64 count, UINT step) { h.ptr += (SIZE_T)(count * step); return h; }
inline D3D12_GPU_DESCRIPTOR_HANDLE Offset(D3D12_GPU_DESCRIPTOR_HANDLE h, UINT64 count, UINT step) { h.ptr += count * step; return h; }

inline D3D12_SHADER_RESOURCE_VIEW_DESC TextureSrv(DXGI_FORMAT format)
{
    D3D12_SHADER_RESOURCE_VIEW_DESC d = {};
    d.Format = format;
    d.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    d.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    d.Texture2D.MipLevels = 1;
    return d;
}
inline D3D12_UNORDERED_ACCESS_VIEW_DESC TextureUav(DXGI_FORMAT format)
{
    D3D12_UNORDERED_ACCESS_VIEW_DESC d = {};
    d.Format = format;
    d.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    return d;
}
inline D3D12_UNORDERED_ACCESS_VIEW_DESC RawBufferUav(UINT dwords)
{
    D3D12_UNORDERED_ACCESS_VIEW_DESC d = {};
    d.Format = DXGI_FORMAT_R32_TYPELESS;
    d.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    d.Buffer.NumElements = dwords;
    d.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
    return d;
}
inline D3D12_RENDER_TARGET_VIEW_DESC TextureRtv(DXGI_FORMAT format)
{
    D3D12_RENDER_TARGET_VIEW_DESC d = {};
    d.Format = format;
    d.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    return d;
}

// gpu.cpp
void UseGameDevice(ID3D12Device* device);   // the game has one device; we use the same one
ID3D12Device* GameDevice();
UINT DescriptorStep();                      // size of one CBV/SRV/UAV descriptor
UINT TargetStep();                          // size of one render target descriptor

HRESULT CreateRootSignature(ID3D12Device* device, const D3D12_ROOT_PARAMETER* parameters, UINT count, ID3D12RootSignature** result);
HRESULT CreateComputePipeline(ID3D12Device* device, ID3D12RootSignature* root, D3D12_SHADER_BYTECODE shader, ID3D12PipelineState** result);

// Fills in the parts that all our draw pipelines share: one render target, no depth test, no vertex data.
D3D12_GRAPHICS_PIPELINE_STATE_DESC DrawPipelineDesc(ID3D12RootSignature* root, D3D12_SHADER_BYTECODE vertex, D3D12_SHADER_BYTECODE pixel, DXGI_FORMAT target);

inline D3D12_ROOT_PARAMETER RootConstants(UINT count, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL)
{
    D3D12_ROOT_PARAMETER p = {};
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p.Constants.Num32BitValues = count;
    p.ShaderVisibility = visibility;
    return p;
}
inline D3D12_ROOT_PARAMETER RootUav(UINT shaderRegister)
{
    D3D12_ROOT_PARAMETER p = {};
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    p.Descriptor.ShaderRegister = shaderRegister;
    return p;
}
inline D3D12_ROOT_PARAMETER RootTable(const D3D12_DESCRIPTOR_RANGE* ranges, UINT count, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL)
{
    D3D12_ROOT_PARAMETER p = {};
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p.DescriptorTable.NumDescriptorRanges = count;
    p.DescriptorTable.pDescriptorRanges = ranges;
    p.ShaderVisibility = visibility;
    return p;
}

// Runs a finished command list and has the queue raise the fence afterwards, so we can tell when it is done.
void Submit(ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list, ID3D12Fence* fence, UINT64& frameValue, UINT64& nextValue);
