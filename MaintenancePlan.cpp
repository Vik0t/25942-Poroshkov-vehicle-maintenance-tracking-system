#include "MaintenancePlan.hpp"
#include "MaintenanceCriterion.hpp"

bool MaintenancePlan::isDue(int currentMileage, std::chrono::sys_days today) const {
    const MileageCriterion byMileage{dueMileage};
    const DateCriterion byDate{dueDate};
    const MaintenanceCriterion* criteria[] = {&byMileage, &byDate};

    for (const MaintenanceCriterion* criterion : criteria) {
        if (criterion->isDue(currentMileage, today)) {
            return true;
        }
    }
    return false;
}