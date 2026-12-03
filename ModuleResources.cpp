#include "Globals.h"
#include "ModuleResources.h"
#include "Application.h"
#include "ModuleD3D12.h"

#include <string>

static void setName(ID3D12Resource* resource, const char* name)
{
    if (name)
        resource->SetName(std::wstring(name, name + strlen(name)).c_str());
}

bool ModuleResources::init()
{
    ID3D12Device5* device = app->getD3D12()->getDevice();

    return SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator)))
        && SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList)));
}

// Method to create an upload buffer
ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const char* name)
{
    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    if (FAILED(app->getD3D12()->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
        return nullptr;

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    if (FAILED(buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData))))
        return nullptr;
    memcpy(pData, data, size);
    buffer->Unmap(0, nullptr);

    setName(buffer.Get(), name);
    return buffer;
}

// Method to create a default buffer
ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, const char* name)
{
    ModuleD3D12* d3d12 = app->getD3D12();
    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer))))
        return nullptr;

    ComPtr<ID3D12Resource> staging = createUploadBuffer(data, size);
    if (!staging)
        return nullptr;

    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);
    commandList->CopyBufferRegion(buffer.Get(), 0, staging.Get(), 0, size);
    commandList->Close();

    ID3D12CommandList* lists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);
    d3d12->waitForGPU();

    setName(buffer.Get(), name);
    return buffer;
}