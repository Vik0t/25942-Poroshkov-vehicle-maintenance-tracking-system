#include "CarManagement.hpp"

#include <QProcess>
#include <QTemporaryDir>
#include <sqlite3.h>
#include <iostream>
#include <stdexcept>

namespace {
using namespace std::chrono;
constexpr sys_days visit{year{2028}/12/6};

void check(bool condition, const char* message) {
    if (!condition) throw std::logic_error(message);
}

template<class Action>
void expectError(Action action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::logic_error("Expected operation to be rejected");
}

ServiceOrder oil(int mileage, sys_days date = visit, int carId = 1) {
    ServiceOrder order(0, "John", "Service", carId, date, mileage);
    order.addWork(Work(1, "Oil change", 50));
    order.addMaterial(Material(1, "Engine oil", 30));
    order.close();
    return order;
}

void seed(Database& db) {
    db.CreateTables();
    db.addOwner(Owner(1, "John", "", ""));
    db.addCar(Car(1, 1, "A", "Honda", "Civic", 2019, 29900, 0));
    db.saveMaintenancePlan(MaintenancePlan(1, "Oil change", 30000, visit, 1, 10000, days{365}));
}

void checkClosed(ServiceOrder& order) {
    check(order.isClosed(), "Order is still open");
    expectError([&] { order.close(); });
    expectError([&] { order.addWork(Work(2, "Filter", 20)); });
    expectError([&] { order.removeWork(1); });
    expectError([&] { order.addMaterial(Material(2, "Filter", 15)); });
    expectError([&] { order.removeMaterial(1); });
    check(order.getWorks().size() == 1 && order.getWorks()[0].getCost() == 50, "Changed work");
    check(order.getMaterials().size() == 1 && order.getMaterials()[0].getCost() == 30, "Changed material");
}

void orders(const std::string& path) {
    {
        Database db(path);
        seed(db);
        check(db.carExists(1) && !db.carExists(2), "Car lookup");
        check(!db.serviceOrderExists(1), "Unexpected order");
        ServiceOrder empty(0, "John", "Service", 1, visit, 29900);
        expectError([&] { empty.close(); });
        check(!empty.isClosed(), "Empty order was closed");
        auto order = oil(31000);
        checkClosed(order);
        db.saveServiceOrder(order);
    }
    Database db(path);
    check(db.serviceOrderExists(1), "Order not found after restart");
    auto history = db.findServiceHistory(1);
    check(history.size() == 1, "Missing saved order");
    check(history.front().getVisitedDate() == visit, "Visit date changed after restart");
    checkClosed(history.front());
}

void plans(Database& db) {
    auto plan = db.findMaintenancePlansByCar(1).at(0);
    check(!plan.isDue(29999, visit - days{1}), "Premature service");
    check(plan.isDue(30000, visit - days{1}), "Mileage boundary");
    check(plan.isDue(29999, visit), "Date boundary");
    db.updateCarMileage(1, 30000);
    expectError([&] { db.updateCarMileage(1, 29999); });
    check(db.findServiceHistory(1).empty(), "Odometer created an order");
    db.saveServiceOrder(oil(31000));
    auto next = db.findMaintenancePlansByCar(1).at(0);
    check(next.getDueMileage() == 41000 && next.getDueDate() == visit + days{365}, "Wrong interval");
    const sys_days manualDate{year{2029}/9/1};
    db.saveMaintenancePlan(MaintenancePlan(1, "Oil change", 39000, manualDate, 1, 10000, days{365}));
    db.saveServiceOrder(oil(19000, visit - days{400}));
    db.saveServiceOrder(oil(30500));
    auto manual = db.findMaintenancePlansByCar(1).at(0);
    check(manual.getDueMileage() == 39000 && manual.getDueDate() == manualDate, "Manual plan lost");
    db.saveServiceOrder(oil(32000));
    check(db.findMaintenancePlansByCar(1).at(0).getDueMileage() == 42000, "Later visit ignored");
}

void history(const std::string& path) {
    {
        Database db(path);
        seed(db);
        db.saveServiceOrder(oil(31000));
        db.saveServiceOrder(oil(20000, visit - days{20}));
        db.saveServiceOrder(ServiceOrder(0, "John", "Open", 1, visit, 33000));
        db.updateCarMileage(1, 35000);
        db.updateOwner(Owner(1, "Иван", "Адрес", "+7 000"));
        db.updateCar(Car(1, 1, "А001", "Honda", "Civic Sport", 2020, 36000, 555));
        expectError([&] { db.updateOwner(Owner(1, "  ", "", "")); });
        expectError([&] { db.updateOwner(Owner(99, "Other", "", "")); });
        expectError([&] { db.updateCar(Car(1, 1, "В002", "BMW", "M3", 2004, 35999, 0)); });
        expectError([&] { db.updateCar(Car(1, 1, "", "BMW", "M3", 2004, 36000, 0)); });
        expectError([&] { db.updateCar(Car(1, 99, "В002", "BMW", "M3", 2004, 36000, 0)); });
        expectError([&] { db.updateCar(Car(99, 1, "В002", "BMW", "M3", 2004, 36000, 0)); });
    }
    Database db(path);
    const auto updated = db.findOwnerById(1);
    check(updated && updated->getOwnerName() == "Иван" && updated->getOwnerAddress() == "Адрес"
          && updated->getOwnerPhone() == "+7 000" && db.findAllOwners().size() == 1, "Owner edit");
    const auto cars = db.findCarsByOwner(1);
    check(cars.size() == 1 && cars[0].getId() == 1 && cars[0].getPlateNumber() == "А001"
          && cars[0].getBrand() == "Honda" && cars[0].getModel() == "Civic Sport"
          && cars[0].getYear() == 2020 && cars[0].getMileage() == 36000 && cars[0].getPrice() == 555, "Car edit");
    const int owner = db.addOwner(Owner(0, "Анна", "", ""));
    const int other = db.addCar(Car(0, owner, "B", "Kia", "Rio", 2019, 10000, 0));
    check(db.findCarsByOwner(owner).at(0).getId() == other, "Wrong owner");
    db.saveServiceOrder(oil(18000, visit, other));
    db.updateCar(Car(1, owner, "А001", "Honda", "Civic Sport", 2020, 36000, 555));
    check(db.findCarsByOwner(1).empty() && db.findCarsByOwner(owner).size() == 2, "Transfer");
    check(db.findMaintenancePlansByCar(1).at(0).getDueMileage() == 41000, "Edit moved the plan");
    const auto h = db.findServiceHistory(1);
    check(h.size() == 2 && h[0].getMileageAtVisit() == 20000 && h[1].getMileageAtVisit() == 31000
          && h[1].getCustomerName() == "John",
          "History filter, sort or mileage snapshot");
}

void runSql(const std::string& path, const char* sql) {
    sqlite3* db = nullptr;
    check(sqlite3_open(path.c_str(), &db) == SQLITE_OK, "Open test database");
    const int result = sqlite3_exec(db, sql, nullptr, nullptr, nullptr);
    sqlite3_close(db);
    check(result == SQLITE_OK, "Test SQL failed");
}

void checkOrderRows(const std::string& path, int expected) {
    sqlite3* db = nullptr;
    check(sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK, "Reopen database");
    sqlite3_stmt* query = nullptr;
    const char* sql = "SELECT (SELECT COUNT(*) FROM ServiceOrders), "
                      "(SELECT COUNT(*) FROM OrderWorks), (SELECT COUNT(*) FROM OrderMaterials)";
    const bool match = sqlite3_prepare_v2(db, sql, -1, &query, nullptr) == SQLITE_OK
        && sqlite3_step(query) == SQLITE_ROW && sqlite3_column_int(query, 0) == expected
        && sqlite3_column_int(query, 1) == expected && sqlite3_column_int(query, 2) == expected;
    sqlite3_finalize(query);
    sqlite3_close(db);
    check(match, "Unexpected order, work or material count");
}

void rollback(const std::string& path) {
    {
        Database db(path);
        seed(db);
        runSql(path, "CREATE TRIGGER stop BEFORE UPDATE ON MaintenancePlans "
                     "BEGIN SELECT RAISE(ABORT, 'stop'); END");
        expectError([&] { db.saveServiceOrder(oil(31000)); });
    }
    Database db(path);
    checkOrderRows(path, 0);
    check(db.findCarsByOwner(1).at(0).getMileage() == 29900, "Odometer escaped rollback");
    const auto plan = db.findMaintenancePlansByCar(1).at(0);
    check(plan.getDueMileage() == 30000 && plan.getDueDate() == visit, "Plan escaped rollback");
    runSql(path, "DROP TRIGGER stop");
    db.saveServiceOrder(oil(31000));
    checkOrderRows(path, 1);
    const auto next = db.findMaintenancePlansByCar(1).at(0);
    check(db.findCarsByOwner(1).at(0).getMileage() == 31000 && next.getDueMileage() == 41000 &&
          next.getDueDate() == visit + days{365}, "Retry failed");
}

void catalog(const std::string& path) {
    int workId, materialId;
    {
        Database db(path);
        seed(db);
        workId = db.addCatalogItem(CatalogKind::Work, "Полировка", 600);
        materialId = db.addCatalogItem(CatalogKind::Material, "Паста", 150);
        expectError([&] { db.addCatalogItem(CatalogKind::Work, "Полировка", 100); });
        ServiceOrder order(0, "John", "Service", 1, visit, 31000);
        order.addWork(Work(workId, "Полировка", 550));
        order.addMaterial(Material(materialId, "Паста", 150));
        order.close();
        db.saveServiceOrder(order);
    }
    Database db(path);
    db.CreateTables();
    const auto works = db.findCatalog(CatalogKind::Work);
    const auto materials = db.findCatalog(CatalogKind::Material);
    check(works.size() == 3 && works.back().id == workId && works.back().defaultCost == 600, "Work catalog");
    check(materials.size() == 3 && materials.back().id == materialId && materials.back().name == "Паста", "Material catalog");
    const auto history = db.findServiceHistory(1);
    check(history.at(0).getWorks().at(0).getCost() == 550, "Visit price replaced by catalog price");
}

void schedule(Database& db) {
    const int owner = db.addOwner(Owner(0, "Анна", "", ""));
    const int car = db.addCar(Car(0, owner, "B", "Kia", "Rio", 2019, 10000, 0));
    db.saveMaintenancePlan(MaintenancePlan(car, "Oil change", 10400, visit, 1, 10000, days{365}));
    db.saveMaintenancePlan(MaintenancePlan(1, "Filter", 37000, visit + days{90}, 2, 20000, days{180}));
    db.saveServiceOrder(oil(31000));

    const auto entries = db.findAllServices();
    check(entries.size() == 3, "Missing or duplicate plan");
    check(entries[0].ownerId == owner && entries[0].ownerName == "Анна" &&
          entries[0].plan.getCarId() == car && entries[0].car.find("Kia Rio") != std::string::npos,
          "Wrong car or owner in schedule");
    check(entries[1].plan.getWorkId() == 2 && entries[1].plan.getDueMileage() == 37000,
          "Oil change moved the filter deadline");
    check(entries[2].mileage == 31000 && entries[2].plan.getDueMileage() == 41000,
          "Outdated oil deadline");
}

void demo(const QString& dir, const char* program) {
    Database live((dir + "/service.db").toStdString());
    live.CreateTables();
    live.addOwner(Owner(1, "Анна", "", ""));
    live.addCar(Car(1, 1, "B", "Kia", "Rio", 2019, 10000, 0));
    for (int i = 0; i < 2; ++i) {
        QProcess process;
        process.setWorkingDirectory(dir);
        process.start(QString::fromLocal8Bit(program), QStringList{});
        check(process.waitForFinished() && process.exitCode() == 0, "Demo failed");
    }
    check(live.findServiceHistory(1).empty() && live.findCarsByOwner(1).at(0).getMileage() == 10000,
          "Demo changed live car");
    Database sample((dir + "/demo.db").toStdString());
    check(sample.findServiceHistory(1).size() == 2 && sample.findServiceHistory(2).empty(), "Demo duplicates");
}
}

int main(int argc, char** argv) {
    try {
        check(argc == 3, "Expected scenario and path to car_demo");
        QTemporaryDir directory;
        check(directory.isValid(), "Temporary folder unavailable");
        const auto path = directory.filePath("test.db").toStdString();
        const std::string scenario = argv[1];
        if (scenario == "orders") orders(path);
        else if (scenario == "history") history(path);
        else if (scenario == "rollback") rollback(path);
        else if (scenario == "catalog") catalog(path);
        else if (scenario == "demo") demo(directory.path(), argv[2]);
        else {
            Database db(path);
            seed(db);
            if (scenario == "plans") plans(db);
            else if (scenario == "schedule") schedule(db);
            else throw std::logic_error("Unknown scenario");
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
