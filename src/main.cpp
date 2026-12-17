#include "DemoData.hpp"
#include <format>
#include <iostream>

int main() {
    Database db("demo.db");
    db.CreateTables();
    prepareDemo(db);

    const auto ownerCars = db.findCarsByOwner(1);
    for (const Car& car : ownerCars) {
        std::cout << car.getBrand() << " " << car.getModel() << '\n';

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
            std::cout << "  закрытых нарядов пока нет\n";
        }

        for (const ServiceOrder& order : history) {
            std::cout << "  наряд №" << order.getOrderId()
                      << " — " << order.getServiceType() << '\n';
        }
    }

    return 0;
}
