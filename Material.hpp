#pragma once

#include <string>

class Material {
    int materialId;
    public:
    std::string materialName;
    int materialCost;

    Material(int materialId, const std::string& materialName, int materialCost)
        : materialId(materialId), materialName(materialName), materialCost(materialCost) {}

    int getMaterialId() const { return materialId; }
};