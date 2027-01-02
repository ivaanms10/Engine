#include "Globals.h"
#include "Model.h"

#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_EXTERNAL_IMAGE
#define TINYGLTF_IMPLEMENTATION
#include "tiny_gltf.h"
#include "ImGuizmo.h"
#include <filesystem>

// Loads a .gltf file. Returns false if the file cannot be loaded.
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
    name = std::filesystem::path(assetFileName).filename().string();
    const std::filesystem::path basePath = std::filesystem::path(assetFileName).parent_path();

    materials.clear();
    materials.reserve(model.materials.size());
    for (const tinygltf::Material& gltfMaterial : model.materials){
        BasicMaterial& material = materials.emplace_back();
        if (!material.load(model, gltfMaterial.pbrMetallicRoughness, basePath)) {
			return false;
        }
    }

    if (!defaultMaterial.load(model, tinygltf::PbrMetallicRoughness(), basePath)) {
        return false;
    }

    meshes.clear();

    for (const tinygltf::Mesh& gltfMesh : model.meshes){
        for (const tinygltf::Primitive& primitive : gltfMesh.primitives){
            if (primitive.mode == TINYGLTF_MODE_TRIANGLES){
                Mesh& mesh = meshes.emplace_back();
                mesh.load(model, primitive);
                LOG("Mesh loaded: %u vertices, %u indices", mesh.getNumVertices(), mesh.getNumIndices());
            }
        }
    }

    return true;
}

// Returns the material at the given index, or the default material if the index is invalid.
const BasicMaterial& Model::getMaterial(int index) const
{
    return (index >= 0 && index < int(materials.size())) ? materials[index] : defaultMaterial;
}

// Sets the translation, rotation, and scale of the model, and updates the model matrix accordingly.
void Model::setTransform(const Vector3& newTranslation, const Vector3& newRotation, const Vector3& newScale)
{
    translation = newTranslation;
    rotation = newRotation;
    scale = newScale;

    ImGuizmo::RecomposeMatrixFromComponents(&translation.x, &rotation.x, &scale.x, &modelMatrix._11);
}

// Sets the model matrix directly, and decomposes it into translation, rotation, and scale components.
void Model::setModelMatrix(const Matrix& matrix)
{
    modelMatrix = matrix;
    ImGuizmo::DecomposeMatrixToComponents(&modelMatrix._11, &translation.x, &rotation.x, &scale.x);
}