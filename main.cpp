#include "CarManagement.hpp"
#include <iostream>

int main() {

    Owner owner(1, "John Doe", "123 Main St", "555-1234");

  
    Car car1(1, 1, "12345", "Toyota", "Camry", 2020, 15000, 20000);
    Car car2(2, 1, "67890", "Honda", "Civic", 2019, 20000, 15000);

    std::vector<Car> cars = {car1, car2};

    std::vector<Car> ownerCars = Car::findCarsByOwner(cars, owner.getOwnerId());
    const std::chrono::sys_days visitDate{std::chrono::year{2026}/12/7};

    
    ServiceOrder serviceOrder(1, owner.getOwnerName(), "Oil Change",
                          car1.getId(), visitDate, car1.mileage);
    std::cout << "mileage at visit: " << serviceOrder.getMileageAtVisit() << '\n';

    MaintenancePlan maintenancePlan(car1.getId(), "Oil Change", 21000, std::chrono::sys_days{std::chrono::year{2024}/6/1}, 1, 10000, std::chrono::days{365});
    std::cout << "is maintenance due? " << maintenancePlan.isDue(car1.mileage, std::chrono::sys_days{std::chrono::year{2024}/6/1}) << '\n';

    car1.mileage = 25000; 
    std::cout << "is maintenance due after update? " << maintenancePlan.isDue(car1.mileage, std::chrono::sys_days{std::chrono::year{2024}/6/1}) << '\n';

    maintenancePlan.isDue(car1.mileage, std::chrono::sys_days{std::chrono::year{2024}/6/1});

    Work work(1, "Oil Change", 50);
    Material material(1, "Engine Oil", 30);
    serviceOrder.addWork(work);
    serviceOrder.addMaterial(material);


    serviceOrder.close();
    maintenancePlan.updateAfterService(serviceOrder);
    std::cout << "maintenance plan updated after service. new due mileage: " << maintenancePlan.getDueMileage() << '\n';

    std::vector<ServiceOrder> orders{serviceOrder};

    for (const Car& car : ownerCars) {
        std::cout << car.vehicleBrand << " " << car.model << '\n';

        std::vector<ServiceOrder> history = Car::findServiceHistory(orders, car.getId());

        if (history.empty()) {
            std::cout << "  Закрытых нарядов пока нет\n";
        }

        for (const ServiceOrder& order : history) {
            std::cout << "  Наряд №" << order.getOrderId()
                      << " — " << order.getServiceType() << '\n';
        }
    }

    return 0;
}