#pragma once

#include <string>
#include "Material.hpp"
#include "Work.hpp"
#include <vector>
#include <chrono>


class ServiceOrder { 
    int orderId;
    int carId;
    std::chrono::sys_days visitedDate;
    std::vector<Material> materials;
    std::vector<Work> works;
    int mileageAtVisit;
    bool isClosed = false;
public:
    std::string customerName;
    std::string serviceType;
    
    
    bool hasWork(int workId) const {
        for (const auto& work : works) {
            if (work.getWorkId() == workId) {
                return true;
            }
        }
        return false;
    }

    
    void addWork(Work work) {
        if (isClosed) {
            throw std::runtime_error("Cannot add work to a closed service order.");
        }
        works.push_back(work);
    }
    void addMaterial(Material material) {
        if (isClosed) {
            throw std::runtime_error("Cannot add material to a closed service order.");
        }
        materials.push_back(material);
    }

    void removeWork(int workId) {
        if (isClosed) {
            throw std::runtime_error("Cannot remove work from a closed service order.");
        }
        for (auto it = works.begin(); it != works.end(); ++it) {
            if (it->getWorkId() == workId) {
                works.erase(it);
                break;
            }
        }
    }
    void removeMaterial(int materialId) {
        if (isClosed) {
            throw std::runtime_error("Cannot remove material from a closed service order.");
        }
        for (auto it = materials.begin(); it != materials.end(); ++it) {
            if (it->getMaterialId() == materialId) {
                materials.erase(it);
                break;
            }
        }
    }

    void close() {
        if (isClosed) {
            throw std::runtime_error("Service order is already closed.");
        }
        if (works.empty()) {
            throw std::runtime_error("Cannot close service order with no works.");
        }
        isClosed = true;
    }


    ServiceOrder(int orderId, const std::string& customerName, const std::string& serviceType, int carId, std::chrono::sys_days visitedDate, int mileageAtVisit = 0)
        : orderId(orderId), customerName(customerName), serviceType(serviceType), carId(carId), visitedDate(visitedDate), mileageAtVisit(mileageAtVisit) {}

    ServiceOrder() : orderId(0), customerName(""), serviceType(""), carId(0), isClosed(false), visitedDate(std::chrono::sys_days{std::chrono::year{2024}/6/1}), mileageAtVisit(0) {}

    ServiceOrder(const ServiceOrder&) = default;

    int getCarId() const { return carId; }
    int getOrderId() const { return orderId; }
    int getMileageAtVisit() const { return mileageAtVisit; }
    const std::vector<Material>& getMaterials() const { return materials; }
    const std::vector<Work>& getWorks() const { return works; }
    std::string getCustomerName() const { return customerName; }
    std::string getServiceType() const { return serviceType; }
    int getStatus() const { return isClosed ? 1 : 0; }
    std::chrono::sys_days getVisitedDate() const { return visitedDate; }
};