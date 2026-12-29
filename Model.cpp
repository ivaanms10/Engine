#include "Globals.h"
#include "Model.h"

#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_EXTERNAL_IMAGE
#define TINYGLTF_IMPLEMENTATION
#include "tiny_gltf.h"

bool Model::load(const std::string& assetFileName)
{
    tinygltf::TinyGLTF gltfContext;
    tinygltf::Model model;
    std::string error, warning;

    const bool loadOk = gltfContext.LoadASCIIFromFile(&model, &error, &warning, assetFileName);

    if (!warning.empty()){
        LOG("Warning loading %s: %s", assetFileName.c_str(), warning.c_str());
    }

    if (!loadOk){
        LOG("Error loading %s: %s", assetFileName.c_str(), error.c_str());
        return false;
    }
    LOG("glTF loaded: %s (%zu meshes, %zu materials, %zu textures)", assetFileName.c_str(), model.meshes.size(), model.materials.size(), model.textures.size());

    return true;
}