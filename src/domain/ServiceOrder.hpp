#pragma once

#include "Material.hpp"
#include "Work.hpp"

#include <chrono>
#include <stdexcept>
#include <string>
#include <vector>

class ServiceOrder {
    int orderId;
    std::string customerName;
    std::string serviceType;
    int carId;
    std::chrono::sys_days visitedDate;
    std::vector<Material> materials;
    std::vector<Work> works;
    int mileageAtVisit;
    bool closed = false;

    void checkOpen() const {
        if (closed) throw std::runtime_error("Наряд уже закрыт");
    }

public:
    ServiceOrder(int orderId, const std::string& customerName, const std::string& serviceType,
                 int carId, std::chrono::sys_days visitedDate, int mileageAtVisit = 0)
        : orderId(orderId), customerName(customerName), serviceType(serviceType),
          carId(carId), visitedDate(visitedDate), mileageAtVisit(mileageAtVisit) {}

    bool hasWork(int workId) const {
        for (const auto& work : works) {
            if (work.getWorkId() == workId) {
                return true;
            }
        }
        return false;
    }

    void addWork(const Work& work) {
        checkOpen();
        works.push_back(work);
    }

    void addMaterial(const Material& material) {
        checkOpen();
        materials.push_back(material);
    }

    void removeWork(int workId) {
        checkOpen();
        for (auto it = works.begin(); it != works.end(); ++it) {
            if (it->getWorkId() == workId) {
                works.erase(it);
                break;
            }
        }
    }

    void removeMaterial(int materialId) {
        checkOpen();
        for (auto it = materials.begin(); it != materials.end(); ++it) {
            if (it->getMaterialId() == materialId) {
                materials.erase(it);
                break;
            }
        }
    }

    void close() {
        checkOpen();
        if (works.empty()) {
            throw std::runtime_error("В наряде нет работ");
        }
        closed = true;
    }

    int getCarId() const { return carId; }
    int getOrderId() const { return orderId; }
    int getMileageAtVisit() const { return mileageAtVisit; }
    const std::vector<Material>& getMaterials() const { return materials; }
    const std::vector<Work>& getWorks() const { return works; }
    const std::string& getCustomerName() const { return customerName; }
    const std::string& getServiceType() const { return serviceType; }
    bool isClosed() const { return closed; }
    std::chrono::sys_days getVisitedDate() const { return visitedDate; }
};
