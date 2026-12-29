#include "Globals.h"
#include "Mesh.h"
#include "Application.h"
#include "ModuleResources.h"

#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_EXTERNAL_IMAGE
#include "tiny_gltf.h"

namespace
{
    struct Vertex
    {
        Vector3 position;
        Vector2 texCoord0;
    };

    bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model, int accessorIndex)
    {
        const tinygltf::Accessor& accessor = model.accessors[accessorIndex];
        if (accessor.bufferView < 0 || accessor.sparse.isSparse) {
            return false;
        }

        const size_t accessorElemSize = size_t(tinygltf::GetComponentSizeInBytes(accessor.componentType) * tinygltf::GetNumComponentsInType(accessor.type));
        if (elemCount != accessor.count || elemSize != accessorElemSize) {
            return false;
        }

        const tinygltf::BufferView& view = model.bufferViews[accessor.bufferView];
        const uint8_t* src = &model.buffers[view.buffer].data[view.byteOffset + accessor.byteOffset];
        const size_t srcStride = accessor.ByteStride(view);

        for (size_t i = 0; i < elemCount; ++i)
        {
            memcpy(data + i * stride, src + i * srcStride, elemSize);
        }

        return true;
    }

    bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model,
        const std::map<std::string, int>& attributes, const char* accessorName)
    {
        auto it = attributes.find(accessorName);
        if (it != attributes.end())
        {
            return loadAccessorData(data, elemSize, stride, elemCount, model, it->second);
        }
        return false;
    }
}

void Mesh::load(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
    auto itPos = primitive.attributes.find("POSITION");
    if (itPos == primitive.attributes.end()) return;

    numVertices = uint32_t(model.accessors[itPos->second].count);
    std::vector<Vertex> vertices(numVertices);
    uint8_t* vertexData = (uint8_t*)vertices.data();

    bool ok = loadAccessorData(vertexData + offsetof(Vertex, position), sizeof(Vector3), sizeof(Vertex),
                               numVertices, model, itPos->second);
    if (ok)
        loadAccessorData(vertexData + offsetof(Vertex, texCoord0), sizeof(Vector2), sizeof(Vertex),
                         numVertices, model, primitive.attributes, "TEXCOORD_0");

    ModuleResources* resources = app->getResources();
    vertexBuffer = resources->createDefaultBuffer(vertices.data(), numVertices * sizeof(Vertex), "MeshVB");

    vertexView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexView.StrideInBytes = sizeof(Vertex);
    vertexView.SizeInBytes = numVertices * sizeof(Vertex);

    if (primitive.indices >= 0)
    {
        const tinygltf::Accessor& indAcc = model.accessors[primitive.indices];
        if (indAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT ||
            indAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT ||
            indAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)
        {
            indexElementSize = uint32_t(tinygltf::GetComponentSizeInBytes(indAcc.componentType));
            numIndices = uint32_t(indAcc.count);

            std::unique_ptr<uint8_t[]> indices(new uint8_t[numIndices * indexElementSize]);
            loadAccessorData(indices.get(), indexElementSize, indexElementSize, numIndices, model, primitive.indices);

            if (indexElementSize == 1)   // D3D12 has no 8-bit index format: widen to 16 bits
            {
                std::unique_ptr<uint8_t[]> wide(new uint8_t[numIndices * sizeof(uint16_t)]);
                for (uint32_t i = 0; i < numIndices; ++i)
                    reinterpret_cast<uint16_t*>(wide.get())[i] = indices[i];
                indices = std::move(wide);
                indexElementSize = sizeof(uint16_t);
            }

            indexBuffer = resources->createDefaultBuffer(indices.get(), numIndices * indexElementSize, "MeshIB");

            _ASSERTE(indexElementSize == 2 || indexElementSize == 4);
            indexView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
            indexView.Format = (indexElementSize == 4) ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
            indexView.SizeInBytes = numIndices * indexElementSize;
        }
    }

    materialIndex = primitive.material;
}

void Mesh::draw(ID3D12GraphicsCommandList* commandList) const
{
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->IASetVertexBuffers(0, 1, &vertexView);

    if (indexBuffer)
    {
        commandList->IASetIndexBuffer(&indexView);
        commandList->DrawIndexedInstanced(numIndices, 1, 0, 0, 0);
    }
    else
    {
        commandList->DrawInstanced(numVertices, 1, 0, 0);
    }
}
