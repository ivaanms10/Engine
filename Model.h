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
    const std::string& getName() const { return name; }
    size_t getMaterialCount() const { return materials.size(); }

    const Vector3& getTranslation() const { return translation; }
    const Vector3& getRotation() const { return rotation; }
    const Vector3& getScale() const { return scale; }

    void setTransform(const Vector3& newTranslation, const Vector3& newRotation, const Vector3& newScale);
    void setModelMatrix(const Matrix& matrix);
private:
    std::vector<Mesh> meshes;
    std::vector<BasicMaterial> materials;
    BasicMaterial defaultMaterial;   
    std::string name;
    Matrix modelMatrix = Matrix::CreateScale(0.01f);

    Vector3 translation = Vector3::Zero;
    Vector3 rotation = Vector3::Zero;
    Vector3 scale = Vector3(0.01f);
};