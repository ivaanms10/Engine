#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "Application.h"
#include "ModuleD3D12.h"

// Initialize the shader descriptor heap
bool ModuleShaderDescriptors::init()
{
    ID3D12Device* device = app->getD3D12()->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.NumDescriptors = MAX_DESCRIPTORS;
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap)))) {
        return false;
    }

    heap->SetName(L"Shader Descriptors Heap");
    descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    return true;
}

// Allocate a new descriptor and return its index
UINT ModuleShaderDescriptors::allocateDescriptor()
{
    assert(nextFreeSlot < MAX_DESCRIPTORS);
    return nextFreeSlot++;
}

// Create a shader resource view (SRV) for the given texture and return its descriptor index
UINT ModuleShaderDescriptors::createSRV(ID3D12Resource* texture)
{
    UINT index = allocateDescriptor();
    app->getD3D12()->getDevice()->CreateShaderResourceView(texture, nullptr, getCPUHandle(index));

    return index;
}

// Create a constant buffer view (CBV) for the given buffer and return its descriptor index
D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getCPUHandle(UINT index) const
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

// Get the GPU descriptor handle for the given index
D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getGPUHandle(UINT index) const
{
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), index, descriptorSize);
}