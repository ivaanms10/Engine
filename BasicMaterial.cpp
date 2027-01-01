#include "Globals.h"
#include "BasicMaterial.h"
#include "Application.h"
#include "ModuleResources.h"
#include "ModuleShaderDescriptors.h"
#include "tiny_gltf.h"

namespace
{
    struct alignas(D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT) MaterialData
    {
        Vector4 baseColour;
        BOOL hasColourTexture;
    };
    static_assert(sizeof(MaterialData) % D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT == 0);
}

// Loads the material data from the glTF model and creates the necessary GPU resources
bool BasicMaterial::load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& material, const std::filesystem::path& basePath)
{
    ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
    MaterialData data = {};
    data.baseColour = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    data.hasColourTexture = FALSE;

    if (material.baseColorFactor.size() == 4){
        data.baseColour = Vector4(float(material.baseColorFactor[0]), float(material.baseColorFactor[1]), float(material.baseColorFactor[2]), float(material.baseColorFactor[3]));
    }
    colourTexSRV = descriptors->getNullTexture2DSRV();

    const int textureIndex = material.baseColorTexture.index;
    if (textureIndex >= 0 && textureIndex < int(model.textures.size())){
        const int imageIndex = model.textures[textureIndex].source;

        if (imageIndex >= 0 && imageIndex < int(model.images.size()) && !model.images[imageIndex].uri.empty()){
            const std::string& uri = model.images[imageIndex].uri;

            colourTex = app->getResources()->createTextureFromFile((basePath / uri).wstring(), "BaseColourTexture");
            if (colourTex){
                colourTexSRV = descriptors->createSRV(colourTex.Get());
                data.hasColourTexture = TRUE;
            }else{
                LOG("Material: could not load the colour texture %s", uri.c_str());
            }
        }
    }

    materialBuffer = app->getResources()->createDefaultBuffer(&data, sizeof(data), "MaterialBuffer");
    if (!materialBuffer) {
        return false;
    }

    LOG("Material loaded: colour (%.2f, %.2f, %.2f, %.2f), %s",data.baseColour.x, data.baseColour.y, data.baseColour.z, data.baseColour.w, data.hasColourTexture ? "with colour texture" : "no colour texture");

    return true;
}


// Returns the GPU descriptor handle for the colour texture, or a null texture if none is set
D3D12_GPU_DESCRIPTOR_HANDLE BasicMaterial::getTextureHandle() const
{
    return app->getShaderDescriptors()->getGPUHandle(colourTexSRV);
}