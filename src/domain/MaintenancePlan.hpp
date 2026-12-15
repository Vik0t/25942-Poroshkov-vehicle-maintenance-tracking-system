#pragma once

#include <chrono>
#include <limits>
#include <stdexcept>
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
    MaintenancePlan(int carId, const std::string& serviceType, int dueMileage,
                    std::chrono::sys_days dueDate, int workId, int mileageInterval,
                    std::chrono::days timeInterval)
        : carId(carId), serviceType(serviceType), dueMileage(dueMileage), dueDate(dueDate),
          workId(workId), mileageInterval(mileageInterval), timeInterval(timeInterval) {}

    bool isDue(int currentMileage, std::chrono::sys_days today) const;

    bool updateAfterService(const ServiceOrder& order) {
        if (!order.isClosed() || order.getCarId() != carId || !order.hasWork(workId)) {
            return false;
        }

        if (mileageInterval < 0 || order.getMileageAtVisit() > std::numeric_limits<int>::max() - mileageInterval) {
            throw std::overflow_error("Пробег следующего ТО слишком велик. Проверьте пробег и интервал.");
        }
        dueMileage = order.getMileageAtVisit() + mileageInterval;
        dueDate = order.getVisitedDate() + timeInterval;

        return true;
    }

    int getDueMileage() const { return dueMileage; }
    int getMileageInterval() const { return mileageInterval; }
    int getCarId() const { return carId; }
    int getWorkId() const { return workId; }
    const std::string& getServiceType() const { return serviceType; }
    std::chrono::days getTimeInterval() const { return timeInterval; }
    std::chrono::sys_days getDueDate() const { return dueDate; }
};
