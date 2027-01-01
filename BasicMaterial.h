#pragma once

#include "Globals.h"
#include <filesystem>

namespace tinygltf
{
    class Model;
    struct PbrMetallicRoughness;
}

class BasicMaterial
{
public:
    bool load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const std::filesystem::path& basePath);
    D3D12_GPU_VIRTUAL_ADDRESS getConstantBufferAddress() const { return materialBuffer->GetGPUVirtualAddress(); }
    D3D12_GPU_DESCRIPTOR_HANDLE getTextureHandle() const;

private:
    ComPtr<ID3D12Resource> materialBuffer;                 
    ComPtr<ID3D12Resource> colourTex;
    UINT colourTexSRV = 0; 
};