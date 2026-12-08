#pragma once

#include "Module.h"
#include <string>

class ModuleResources : public Module
{
public:
    bool init() override;

    ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size, const char* name = nullptr);
    ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size, const char* name = nullptr);
    ComPtr<ID3D12Resource> createTextureFromFile(const std::wstring& path, const char* name = nullptr);

private:
    ComPtr<ID3D12CommandAllocator> commandAllocator;
    ComPtr<ID3D12GraphicsCommandList> commandList;
};
