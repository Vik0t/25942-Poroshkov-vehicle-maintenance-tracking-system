#include "CarManagement.hpp"
#include <iostream>

int main() {
    Database db("service.db");
    db.CreateTables();


    Owner owner(1, "John Doe", "123 Main St", "555-1234");
    std::optional<Owner> savedOwner = db.findOwnerById(owner.getOwnerId());

    if (savedOwner.has_value()) {
        owner = *savedOwner;
    } else {
        db.addOwner(owner);
    }

    Car car1(1, 1, "12345", "Toyota", "Camry", 2020, 15000, 20000);
    Car car2(2, 1, "67890", "Honda", "Civic", 2019, 20000, 15000);
    if (!db.carExists(car1.getId())) {
        db.addCar(car1);
    }

    if (!db.carExists(car2.getId())) {
        db.addCar(car2);
    }

    std::vector<Car> cars = {car1, car2};

    std::vector<Car> ownerCars = db.findCarsByOwner(owner.getOwnerId());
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
    if (!db.serviceOrderExists(serviceOrder.getOrderId())) {
        db.saveServiceOrder(serviceOrder);
        if (maintenancePlan.updateAfterService(serviceOrder)) {
            std::cout << "maintenance plan updated after service. new due mileage: " << maintenancePlan.getDueMileage() << '\n';

            db.saveMaintenancePlan(maintenancePlan);
        }
    }

    const std::chrono::sys_days secondVisitDate{std::chrono::year{2027}/12/7};
    ServiceOrder serviceOrder2(2, owner.getOwnerName(), "Oil Change 2",
                          car1.getId(), secondVisitDate, car1.mileage);

    serviceOrder2.addWork(work);
    serviceOrder2.addMaterial(material);
    serviceOrder2.close();

    if (!db.serviceOrderExists(serviceOrder2.getOrderId())) {
        db.saveServiceOrder(serviceOrder2);
        if (maintenancePlan.updateAfterService(serviceOrder2)) {
            std::cout << "maintenance plan updated after service. new due mileage: " << maintenancePlan.getDueMileage() << '\n';

            db.saveMaintenancePlan(maintenancePlan);
        }
    }
    


    std::vector<ServiceOrder> orders{serviceOrder};

    for (const Car& car : ownerCars) {
        std::cout << car.vehicleBrand << " " << car.model << '\n';

        std::vector<ServiceOrder> history = db.findServiceHistory(car.getId());
        std::vector<MaintenancePlan> plans = db.findMaintenancePlansByCar(car.getId());

        if (plans.empty()) {
            std::cout << "  нет планов\n";
        }

        for (const MaintenancePlan& plan : plans) {
            std::cout << plan.getServiceType() << " — ТО при " << plan.getDueMileage()
            << " км, " << std::format("{:%d.%m.%Y}", plan.getDueDate()) << '\n';
        }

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