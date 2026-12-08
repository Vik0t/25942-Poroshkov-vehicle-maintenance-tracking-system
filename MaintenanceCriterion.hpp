#pragma once
#include <chrono>

class MaintenanceCriterion {
public:
    virtual ~MaintenanceCriterion() = default;

    virtual bool isDue(int currentMileage,
                       std::chrono::sys_days today) const = 0;
};

class MileageCriterion : public MaintenanceCriterion {
    int dueMileage;

public:
    explicit MileageCriterion(int limit) : dueMileage(limit) {}

    bool isDue(int currentMileage, std::chrono::sys_days) const override {
        return currentMileage >= dueMileage;
    }
};

class DateCriterion : public MaintenanceCriterion {
    std::chrono::sys_days dueDate;

public:
    explicit DateCriterion(std::chrono::sys_days limit) : dueDate(limit) {}

    bool isDue(int, std::chrono::sys_days today) const override {
        return today >= dueDate;
    }
};