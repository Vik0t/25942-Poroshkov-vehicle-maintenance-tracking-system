#pragma once

#include <string>

class Material {
    int materialId;
    std::string name;
    int cost;

public:
    Material(int materialId, const std::string& name, int cost)
        : materialId(materialId), name(name), cost(cost) {}

    int getMaterialId() const { return materialId; }
    const std::string& getName() const { return name; }
    int getCost() const { return cost; }
};
