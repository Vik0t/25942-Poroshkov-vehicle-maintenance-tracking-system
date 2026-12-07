#include <chrono>
#include "ServiceOrder.hpp"

class MaintenancePlan {
    int carId;
    std::string serviceType;
    int dueMileage;
    std::chrono::sys_days dueDate;

    public:

    MaintenancePlan(int carId, std::string serviceType, int dueMileage, std::chrono::sys_days dueDate) {
        this->carId = carId;
        this->serviceType = serviceType;
        this->dueMileage = dueMileage;
        this->dueDate = dueDate;
    }

    MaintenancePlan(const MaintenancePlan& other) {
        this->carId = other.carId;
        this->serviceType = other.serviceType;
        this->dueMileage = other.dueMileage;
        this->dueDate = other.dueDate;
    }

    bool isDue(int currentMileage, std::chrono::sys_days today) const {
        return currentMileage >= dueMileage || today >= dueDate;
    }



};