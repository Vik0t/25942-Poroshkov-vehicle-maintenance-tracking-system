#pragma once

#include <string>

class Work {
    int workId;
    std::string description;
    int cost;

public:
    Work(int workId, const std::string& description, int cost)
        : workId(workId), description(description), cost(cost) {}

    int getWorkId() const { return workId; }
    const std::string& getDescription() const { return description; }
    int getCost() const { return cost; }
};
