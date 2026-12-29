#pragma once

#include "Mesh.h"
#include <string>
#include <vector>

class Model
{
public:
    bool load(const std::string& assetFileName);

    const std::vector<Mesh>& getMeshes() const { return meshes; }

private:
    std::vector<Mesh> meshes;
};