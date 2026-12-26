#include "gpu.h"
#include "blood_pass.h"

static ID3D12Device* g_device;
static UINT g_descriptorStep, g_targetStep;

void UseGameDevice(ID3D12Device* device)
{
    if (g_device)
        return;
    g_descriptorStep = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    g_targetStep = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    g_device = device;
}

ID3D12Device* GameDevice() { return g_device; }
UINT DescriptorStep() { return g_descriptorStep; }
UINT TargetStep() { return g_targetStep; }

void Submit(ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list, ID3D12Fence* fence, UINT64& frameValue, UINT64& nextValue)
{
    ID3D12CommandList* lists[] = { list };
    ExecuteUnhooked(queue, 1, lists);
    frameValue = nextValue++;
    queue->Signal(fence, frameValue);
}

HRESULT CreateRootSignature(ID3D12Device* device, const D3D12_ROOT_PARAMETER* parameters, UINT count, ID3D12RootSignature** result)
{
    D3D12_ROOT_SIGNATURE_DESC desc = {};
    desc.NumParameters = count;
    desc.pParameters = parameters;
    ID3DBlob *blob = nullptr, *errors = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors);
    if (SUCCEEDED(hr))
        hr = device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(result));
    SafeRelease(blob);
    SafeRelease(errors);
    return hr;
}

HRESULT CreateComputePipeline(ID3D12Device* device, ID3D12RootSignature* root, D3D12_SHADER_BYTECODE shader, ID3D12PipelineState** result)
{
    D3D12_COMPUTE_PIPELINE_STATE_DESC desc = {};
    desc.pRootSignature = root;
    desc.CS = shader;
    return device->CreateComputePipelineState(&desc, IID_PPV_ARGS(result));
}

D3D12_GRAPHICS_PIPELINE_STATE_DESC DrawPipelineDesc(ID3D12RootSignature* root, D3D12_SHADER_BYTECODE vertex, D3D12_SHADER_BYTECODE pixel, DXGI_FORMAT target)
{
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = {};
    d.pRootSignature = root;
    d.VS = vertex;
    d.PS = pixel;
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    d.SampleMask = 0xffffffff;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1;
    d.RTVFormats[0] = target;
    d.SampleDesc.Count = 1;
    return d;
}
