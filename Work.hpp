#pragma once
#include <string>

class Work {
    int workId;
    public:
    std::string workDescription;
    int workCost;

    int getWorkId() const { return workId; }

    Work(int workId, const std::string& workDescription, int workCost)
        : workId(workId), workDescription(workDescription), workCost(workCost) {}
    
};