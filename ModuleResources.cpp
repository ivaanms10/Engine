#include "Globals.h"
#include "ModuleResources.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "DirectXTex.h"

#include <string>
#include <filesystem>
#include <vector>
#include <cstring>

// Helper function to set the name of a D3D12 resource for debugging purposes
static void setName(ID3D12Resource* resource, const char* name)
{
    if (name) {
        resource->SetName(std::wstring(name, name + strlen(name)).c_str());
    }
}

// Initialize the ModuleResources by creating a command allocator and command list
bool ModuleResources::init()
{
    ID3D12Device5* device = app->getD3D12()->getDevice();
    return SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator))) && SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList)));
}

// Method to create an upload buffer
ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const char* name)
{
    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    if (FAILED(app->getD3D12()->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer)))) {
        return nullptr;
    }

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    if (FAILED(buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData)))) {
		return nullptr;
    }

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
    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer)))) {
		return nullptr;
    }

    ComPtr<ID3D12Resource> staging = createUploadBuffer(data, size);
    if (!staging) {
		return nullptr;
    }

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

// Method to create a texture from an image file (dds, tga, png, jpg...)
ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const std::wstring& path, const char* name)
{
    ModuleD3D12* d3d12 = app->getD3D12();
    ID3D12Device* device = d3d12->getDevice();

    ScratchImage image;
    std::wstring ext = std::filesystem::path(path).extension().wstring();
    HRESULT hr;

    if (_wcsicmp(ext.c_str(), L".dds") == 0) {
        hr = LoadFromDDSFile(path.c_str(), DDS_FLAGS_NONE, nullptr, image);
    }
    else if (_wcsicmp(ext.c_str(), L".tga") == 0) {
        hr = LoadFromTGAFile(path.c_str(), nullptr, image);
    }
    else {
        hr = LoadFromWICFile(path.c_str(), WIC_FLAGS_NONE, nullptr, image);
    }
        
    if (FAILED(hr)){
        LOG("Texture error: cannot load %ls (HRESULT 0x%08X)", path.c_str(), (unsigned int)hr);
        return nullptr;
    }

    if (image.GetMetadata().mipLevels == 1 && !IsCompressed(image.GetMetadata().format)){
        ScratchImage mipChain;
        if (SUCCEEDED(GenerateMipMaps(image.GetImages(), image.GetImageCount(),image.GetMetadata(), TEX_FILTER_DEFAULT, 0, mipChain))) {
            image = std::move(mipChain);
        }    
    }

    const TexMetadata& metaData = image.GetMetadata();

    if (metaData.dimension != TEX_DIMENSION_TEXTURE2D){
        LOG("Texture error: %ls is not a 2D texture", path.c_str());
        return nullptr;
    }

    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(metaData.format, UINT64(metaData.width),UINT(metaData.height), UINT16(metaData.arraySize), UINT16(metaData.mipLevels));

    CD3DX12_HEAP_PROPERTIES defaultHeap(D3D12_HEAP_TYPE_DEFAULT);
    ComPtr<ID3D12Resource> texture;
    if (FAILED(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&texture)))) {
        return nullptr;
    }
        
    UINT64 stagingSize = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));

    CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC stagingDesc = CD3DX12_RESOURCE_DESC::Buffer(stagingSize);
    ComPtr<ID3D12Resource> staging;
    if (FAILED(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &stagingDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&staging)))) {
		return nullptr;
    }

    std::vector<D3D12_SUBRESOURCE_DATA> subData;
    subData.reserve(image.GetImageCount());
    for (size_t item = 0; item < metaData.arraySize; ++item){
        for (size_t level = 0; level < metaData.mipLevels; ++level){
            const Image* subImg = image.GetImage(level, item, 0);
            D3D12_SUBRESOURCE_DATA data = { subImg->pixels, static_cast<LONG_PTR>(subImg->rowPitch), static_cast<LONG_PTR>(subImg->slicePitch) };
            subData.push_back(data);
        }
    }

    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);

    UpdateSubresources(commandList.Get(), texture.Get(), staging.Get(), 0, 0, UINT(subData.size()), subData.data());

    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();
    ID3D12CommandList* lists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);
    d3d12->waitForGPU();

    setName(texture.Get(), name);
    return texture;
}