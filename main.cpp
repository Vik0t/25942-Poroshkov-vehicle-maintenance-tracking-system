#include "CarManagement.hpp"
#include <iostream>

int main() {
      // Create an owner
    Owner owner(1, "John Doe", "123 Main St", "555-1234");

    // Create a car
    Car car1(1, 1, "12345", "Toyota", "Camry", 2020, 15000, 20000);

    Car car2(2, 1, "67890", "Honda", "Civic", 2019, 20000, 15000);

    std::vector<Car> cars = {car1, car2};

    std::vector<Car> ownerCars = Car::findCarsByOwner(cars, owner.getOwnerId());

    // Create a service order
    ServiceOrder serviceOrder(1, owner.getOwnerName(), "Oil Change", car1  .getId());

    // Add work and materials to the service order
    Work work(1, "Oil Change", 50);
    Material material(1, "Engine Oil", 30);
    serviceOrder.addWork(work);
    serviceOrder.addMaterial(material);

    // Close the service order
    serviceOrder.close();

    for (const auto& car : ownerCars) {
        std::cout << "Car ID: " << car.getId() << ", Plate Number: " << car.getPlateNumber() << std::endl;
        ServiceOrder order(car.getId(), owner.getOwnerName(), "Oil Change", car.getId());
    }

    std::vector<ServiceOrder> serviceOrders = Car::findServiceHistory({}, car1.getId());

   

    return 0;
}