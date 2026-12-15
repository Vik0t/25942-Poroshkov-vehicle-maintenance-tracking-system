#pragma once

#include <string>

class Car {
    int id = 0;
    int ownerId = 0;
    std::string plateNumber;
    std::string brand;
    std::string model;
    int year = 0;
    int mileage = 0;
    int price = 0;

public:
    Car() = default;

    Car(int id, int ownerId, const std::string& plateNumber, const std::string& brand,
        const std::string& model, int year, int mileage, int price)
        : id(id), ownerId(ownerId), plateNumber(plateNumber), brand(brand),
          model(model), year(year), mileage(mileage), price(price) {}

    int getId() const { return id; }
    int getOwnerId() const { return ownerId; }
    const std::string& getPlateNumber() const { return plateNumber; }
    const std::string& getBrand() const { return brand; }
    const std::string& getModel() const { return model; }
    int getYear() const { return year; }
    int getMileage() const { return mileage; }
    int getPrice() const { return price; }
};
