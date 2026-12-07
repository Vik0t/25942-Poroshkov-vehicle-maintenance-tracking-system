#include <chrono>
#include "ServiceOrder.hpp"

class MaintenancePlan {
    int carId;
    std::string serviceType;
    int dueMileage;
    std::chrono::sys_days dueDate;
    int workId;
    int mileageInterval;
    std::chrono::days timeInterval;

    public:

    MaintenancePlan(int carId, std::string serviceType, int dueMileage, std::chrono::sys_days dueDate, int workId, int mileageInterval, std::chrono::days timeInterval) {
        this->carId = carId;
        this->serviceType = serviceType;
        this->dueMileage = dueMileage;
        this->dueDate = dueDate;
        this->workId = workId;
        this->mileageInterval = mileageInterval;
        this->timeInterval = timeInterval;
    }

    MaintenancePlan(const MaintenancePlan&) = default;

    bool isDue(int currentMileage, std::chrono::sys_days today) const {
        return currentMileage >= dueMileage || today >= dueDate;
    }

    bool updateAfterService(const ServiceOrder& order) {
        if (order.getStatus() != 1 || order.getCarId() != carId || !order.hasWork(workId)) {
            return false;
        }

        dueMileage = order.getMileageAtVisit() + mileageInterval;
        dueDate = order.visitedDate + timeInterval;

        return true;
    }

    int getDueMileage() const { return dueMileage; }
    int getMileageInterval() const { return mileageInterval; }
    int getCarId() const { return carId; }
    int getWorkId() const { return workId; }
    std::string getServiceType() const { return serviceType; }
    std::chrono::days getTimeInterval() const { return timeInterval; }
    std::chrono::sys_days getDueDate() const { return dueDate; }
};