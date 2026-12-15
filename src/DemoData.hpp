#pragma once
#include "CarManagement.hpp"

inline void prepareDemo(Database& db) {
    if (!db.findAllOwners().empty()) return;

    const Owner owner(1, "John Doe", "123 Main St", "555-1234");
    const Car camry(1, 1, "12345", "Toyota", "Camry", 2020, 15000, 20000);
    const Car civic(2, 1, "67890", "Honda", "Civic", 2019, 29900, 15000);

    db.addOwner(owner);
    db.addCar(camry);
    db.addCar(civic);

    using namespace std::chrono;
    const sys_days firstVisit{year{2026}/12/7};
    db.saveMaintenancePlan(MaintenancePlan(camry.getId(), "Замена масла", 15000,
                                           firstVisit, 1, 10000, days{365}));
    db.saveMaintenancePlan(MaintenancePlan(civic.getId(), "Замена масла", 30000,
                                           sys_days{year{2028}/12/6}, 1, 10000, days{365}));
    for (int visit = 0; visit < 2; ++visit) {
        ServiceOrder order(0, owner.getOwnerName(), "Замена масла", camry.getId(),
                           firstVisit + days{365 * visit}, camry.getMileage() + 10000 * visit);
        order.addWork(Work(1, "Замена масла", 50));
        order.addMaterial(Material(1, "Моторное масло", 30));
        order.close();
        db.saveServiceOrder(order);
    }
}
