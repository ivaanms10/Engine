#pragma once

#include <cstdint>

namespace tinygltf { class Model; struct Primitive; }

class Mesh
{
public:
    void load(const tinygltf::Model& model, const tinygltf::Primitive& primitive);
    void draw(ID3D12GraphicsCommandList* commandList) const;

    uint32_t getNumVertices() const { return numVertices; }
    uint32_t getNumIndices() const { return numIndices; }
    int getMaterialIndex() const { return materialIndex; }

private:
    uint32_t numVertices = 0;
    uint32_t numIndices = 0;
    uint32_t indexElementSize = 0;
    int materialIndex = -1;

    ComPtr<ID3D12Resource> vertexBuffer;
    ComPtr<ID3D12Resource> indexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexView = {};
    D3D12_INDEX_BUFFER_VIEW indexView = {};
};
