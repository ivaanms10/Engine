#pragma once

#include "BasicMaterial.h"
#include "Mesh.h"
#include <string>
#include <vector>

class Model
{
public:
    
    bool load(const std::string& assetFileName);
    const std::vector<Mesh>& getMeshes() const { return meshes; }
    const Matrix& getModelMatrix() const { return modelMatrix; }
    const BasicMaterial& getMaterial(int index) const;

private:
    std::vector<Mesh> meshes;
    std::vector<BasicMaterial> materials;
    BasicMaterial defaultMaterial;   
    Matrix modelMatrix = Matrix::CreateScale(0.01f);
};