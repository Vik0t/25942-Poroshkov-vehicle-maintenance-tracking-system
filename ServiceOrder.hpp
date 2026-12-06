#pragma once

#include <string>
#include "Material.hpp"
#include "Work.hpp"
#include <vector>


class ServiceOrder { 
    int orderId;
    std::vector<Material> materials;
    std::vector<Work> works;
    bool isClosed = false;
public:
    std::string customerName;
    std::string serviceType;
    int carId;

    

    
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


    ServiceOrder(int orderId, const std::string& customerName, const std::string& serviceType, int carId)
        : orderId(orderId), customerName(customerName), serviceType(serviceType), carId(carId) {}

    ServiceOrder() : orderId(0), customerName(""), serviceType(""), carId(0), isClosed(false) {}

    ServiceOrder(const ServiceOrder& other)
        : orderId(other.orderId), customerName(other.customerName), serviceType(other.serviceType), carId(other.carId), materials(other.materials), works(other.works), isClosed(other.isClosed) {}

    int getCarId() const { return carId; }
    int getOrderId() const { return orderId; }
    std::string getCustomerName() const { return customerName; }
    std::string getServiceType() const { return serviceType; }
    int getStatus() const { return isClosed ? 1 : 0; }
};