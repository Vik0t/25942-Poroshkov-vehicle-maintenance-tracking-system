#pragma once

#include <string>
#include <vector>
#include "ServiceOrder.hpp"

class Car {
    int id;
    int ownerId;
    public:

    std::string plateNumber;
    std::string vehicleBrand;
    std::string model;
    int year;
    int mileage;
    int price;

    Car(int id, int ownerId, const std::string& plateNumber, const std::string& vehicleBrand, const std::string& model, int year, int mileage, int price) {
        this->id = id;
        this->ownerId = ownerId;
        this->plateNumber = plateNumber;
        this->vehicleBrand = vehicleBrand;
        this->model = model;
        this->year = year;
        this->mileage = mileage;
        this->price = price;
    }


    Car() {
        this->id = 0;
        this->ownerId = 0;
        this->plateNumber = "";
        this->vehicleBrand = "";
        this->model = "";
        this->year = 0;
        this->mileage = 0;
        this->price = 0;
    }

    ~Car() {}

    Car(const Car& other) {
        this->id = other.id;
        this->ownerId = other.ownerId;
        this->plateNumber = other.plateNumber;
        this->vehicleBrand = other.vehicleBrand;
        this->model = other.model;
        this->year = other.year;
        this->mileage = other.mileage;
        this->price = other.price;
    }


    Car(Car&& other) {
        this->id = other.id;
        this->ownerId = other.ownerId;
        this->plateNumber = other.plateNumber;
        this->vehicleBrand = other.vehicleBrand;
        this->model = other.model;
        this->year = other.year;
        this->mileage = other.mileage;
        this->price = other.price;

        other.id = 0;
        other.ownerId = 0;
        other.plateNumber = "";
        other.vehicleBrand = "";
        other.model = "";
        other.year = 0;
        other.mileage = 0;
        other.price = 0;
    }

    
    int getOwnerId() const { return ownerId; }
    int getId() const { return id; }
    const std::string& getPlateNumber() const { return plateNumber; }

    static std::vector<Car> findCarsByOwner(const std::vector<Car>& cars, int ownerId) {
        std::vector<Car> result;
        for (const auto& car : cars) {
            if (car.getOwnerId() == ownerId) {
                result.push_back(car);
            }
        }
        return result;
    }

    static std::vector<ServiceOrder> findServiceHistory(
        const std::vector<ServiceOrder>& orders, int carId) {
        std::vector<ServiceOrder> result;
        for (const auto& order : orders) {
            if (order.getCarId() == carId && order.getStatus() == 1) {
                result.push_back(order);
            }
        }
        return result;
    }
};