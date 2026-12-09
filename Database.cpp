#include "Database.hpp"
#include <sqlite3.h>
#include <stdexcept>
#include "Owner.hpp"
#include "Car.hpp"
#include <utility>
#include "MaintenancePlan.hpp"

Database::Database(const std::string& filename) {
    int result = sqlite3_open(filename.c_str(), &connection);

    if (result != SQLITE_OK) {
        sqlite3_close(connection);
        throw std::runtime_error(sqlite3_errstr(result));
    }

    result = sqlite3_exec(connection, "PRAGMA foreign_keys = ON", nullptr, nullptr, nullptr);
    if (result != SQLITE_OK) {
        sqlite3_close(connection);
        throw std::runtime_error(sqlite3_errstr(result));
    }
}

Database::~Database() {
    sqlite3_close(connection);
}

void Database::CreateTables() {
    const char* schema = R"sql(
        CREATE TABLE IF NOT EXISTS Owners (
            id INTEGER PRIMARY KEY,
            name TEXT NOT NULL,
            address TEXT,
            phone TEXT
        );

        CREATE TABLE IF NOT EXISTS Cars (
            id INTEGER PRIMARY KEY,
            ownerId INTEGER NOT NULL REFERENCES Owners(id),
            plateNumber TEXT NOT NULL,
            brand TEXT NOT NULL,
            model TEXT NOT NULL,
            year INTEGER NOT NULL,
            mileage INTEGER NOT NULL,
            price INTEGER NOT NULL
        );

        CREATE TABLE IF NOT EXISTS ServiceOrders (
            id INTEGER PRIMARY KEY,
            carId INTEGER NOT NULL REFERENCES Cars(id),
            customerName TEXT NOT NULL,
            serviceType TEXT NOT NULL,
            visitedDay INTEGER NOT NULL,
            mileageAtVisit INTEGER NOT NULL,
            isClosed INTEGER NOT NULL CHECK (isClosed IN (0, 1))
        );

        CREATE TABLE IF NOT EXISTS OrderWorks (
            orderId INTEGER NOT NULL REFERENCES ServiceOrders(id),
            lineNo INTEGER NOT NULL,
            workId INTEGER NOT NULL,
            workDescription TEXT NOT NULL,
            workCost INTEGER NOT NULL,
            PRIMARY KEY (orderId, lineNo)
        );

        CREATE TABLE IF NOT EXISTS OrderMaterials (
            orderId INTEGER NOT NULL REFERENCES ServiceOrders(id),
            lineNo INTEGER NOT NULL,
            materialId INTEGER NOT NULL,
            materialName TEXT NOT NULL,
            materialCost INTEGER NOT NULL,
            PRIMARY KEY (orderId, lineNo)
        );


        CREATE TABLE IF NOT EXISTS MaintenancePlans (
            carId INTEGER NOT NULL REFERENCES Cars(id),
            workId INTEGER NOT NULL,
            serviceType TEXT NOT NULL,
            dueMileage INTEGER NOT NULL,
            dueDay INTEGER NOT NULL,
            mileageInterval INTEGER NOT NULL,
            timeIntervalDays INTEGER NOT NULL,
            PRIMARY KEY (carId, workId)
        );
        COMMIT;
    )sql";

    if (sqlite3_exec(connection, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }
    if (sqlite3_exec(connection, schema, nullptr, nullptr, nullptr) != SQLITE_OK) {
        std::string error = sqlite3_errmsg(connection);
        sqlite3_exec(connection, "ROLLBACK", nullptr, nullptr, nullptr);
        throw std::runtime_error("Failed to create tables: " + error);
    }
}

int Database::addOwner(const Owner& owner) {
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO Owners (id, name, address, phone) VALUES (NULLIF(?, 0), ?, ?, ?);";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, owner.getOwnerId());
    sqlite3_bind_text(stmt, 2, owner.getOwnerName().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, owner.ownerAddress.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, owner.ownerPhone.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Failed to execute statement");
    }

    sqlite3_finalize(stmt);
    const auto id = sqlite3_last_insert_rowid(connection);
    if (!std::in_range<int>(id)) {
        throw std::overflow_error("Owner ID is out of range");
    }
    return static_cast<int>(id);
}

std::optional<Owner> Database::findOwnerById(int ownerId) const {
    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, name, COALESCE(address, ''), COALESCE(phone, '') FROM Owners WHERE id = ?;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, ownerId);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        std::string name(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        std::string address(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        std::string phone(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));

        sqlite3_finalize(stmt);
        return Owner(id, name, address, phone);
    } else {
        if (sqlite3_finalize(stmt) != SQLITE_OK) {
            throw std::runtime_error("Failed to finalize statement");
        }
        return std::nullopt;
    }
}

std::vector<Car> Database::findCarsByOwner(int ownerId) const {
    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, ownerId, plateNumber, brand, model, year, mileage, price FROM Cars WHERE ownerId = ?;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, ownerId);

    std::vector<Car> cars;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        int ownerId = sqlite3_column_int(stmt, 1);
        std::string plateNumber(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        std::string brand(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
        std::string model(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4)));
        int year = sqlite3_column_int(stmt, 5);
        int mileage = sqlite3_column_int(stmt, 6);
        int price = sqlite3_column_int(stmt, 7);

        cars.emplace_back(id, ownerId, plateNumber, brand, model, year, mileage, price);
    }

    if (sqlite3_finalize(stmt) != SQLITE_OK) {
        throw std::runtime_error("Failed to finalize statement");
    }

    return cars;
}

std::vector<MaintenancePlan> Database::findMaintenancePlansByCar(int carId) const {
    sqlite3_stmt* stmt;

    const char* sql = "SELECT carId, serviceType, dueMileage, dueDay, workId, mileageInterval, timeIntervalDays FROM MaintenancePlans WHERE carId = ?;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, carId);

    std::vector<MaintenancePlan> plans;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int rowCarId = sqlite3_column_int(stmt, 0);
        std::string serviceType(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        int dueMileage = sqlite3_column_int(stmt, 2);
        auto dueDate = std::chrono::sys_days{std::chrono::days{sqlite3_column_int64(stmt, 3)}};
        int workId = sqlite3_column_int(stmt, 4);
        int mileageInterval = sqlite3_column_int(stmt, 5);
        auto timeInterval = std::chrono::days{sqlite3_column_int64(stmt, 6)};

        plans.emplace_back(rowCarId, serviceType, dueMileage, dueDate,
            workId, mileageInterval, timeInterval);
    }

    if (sqlite3_finalize(stmt) != SQLITE_OK) {
        throw std::runtime_error("Failed to finalize statement");
    }

    return plans;
}

int Database::addCar(const Car& car) {
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO Cars (id, ownerId, plateNumber, brand, model, year, mileage, price) VALUES (NULLIF(?, 0), ?, ?, ?, ?, ?, ?, ?);";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, car.getId());
    sqlite3_bind_int(stmt, 2, car.getOwnerId());
    sqlite3_bind_text(stmt, 3, car.getPlateNumber().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, car.vehicleBrand.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, car.model.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 6, car.year);
    sqlite3_bind_int(stmt, 7, car.mileage);
    sqlite3_bind_int(stmt, 8, car.price);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Failed to execute statement");
    }

    sqlite3_finalize(stmt);
    const auto id = sqlite3_last_insert_rowid(connection);
    if (!std::in_range<int>(id)) {
        throw std::overflow_error("Car ID is out of range");
    }
    return static_cast<int>(id);
}

bool Database::carExists(int carId) const {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT 1 FROM Cars WHERE id = ?;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }

    int result = sqlite3_bind_int(stmt, 1, carId);
    if (result == SQLITE_OK) {
        result = sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);

    if (result == SQLITE_ROW) {
        return true;
    }
    if (result == SQLITE_DONE) {
        return false;
    }
    throw std::runtime_error(sqlite3_errstr(result));
}

bool Database::serviceOrderExists(int orderId) const {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT 1 FROM ServiceOrders WHERE id = ?";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }

    int result = sqlite3_bind_int(stmt, 1, orderId);
    if (result == SQLITE_OK) {
        result = sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);

    if (result == SQLITE_ROW) {
        return true;
    }
    if (result == SQLITE_DONE) {
        return false;
    }
    throw std::runtime_error(sqlite3_errstr(result));
}


void Database::insertOrderHeader(const ServiceOrder& order) {
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO ServiceOrders (id, carId, customerName, serviceType, visitedDay, mileageAtVisit, isClosed) VALUES (NULLIF(?, 0), ?, ?, ?, ?, ?, ?);";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, order.getOrderId());
    sqlite3_bind_int(stmt, 2, order.getCarId());
    sqlite3_bind_text(stmt, 3, order.getCustomerName().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, order.getServiceType().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, static_cast<int>(order.getVisitedDate().time_since_epoch().count()));
    sqlite3_bind_int(stmt, 6, order.getMileageAtVisit());
    sqlite3_bind_int(stmt, 7, order.getStatus());

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Failed to execute statement");
    }

    sqlite3_finalize(stmt);
}

void Database::insertOrderWork(int orderId, int lineNo, const Work& work) {
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO OrderWorks (orderId, lineNo, workId, workDescription, workCost) VALUES (?, ?, ?, ?, ?);";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, orderId);
    sqlite3_bind_int(stmt, 2, lineNo);
    sqlite3_bind_int(stmt, 3, work.getWorkId());
    sqlite3_bind_text(stmt, 4, work.workDescription.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, work.workCost);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Failed to execute statement");
    }

    sqlite3_finalize(stmt);
}

void Database::insertOrderMaterial(int orderId, int lineNo, const Material& material) {
    sqlite3_stmt* stmt;
    const char* sql = "INSERT INTO OrderMaterials (orderId, lineNo, materialId, materialName, materialCost) VALUES (?, ?, ?, ?, ?);";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, orderId);
    sqlite3_bind_int(stmt, 2, lineNo);
    sqlite3_bind_int(stmt, 3, material.getMaterialId());
    sqlite3_bind_text(stmt, 4, material.materialName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, material.materialCost);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Failed to execute statement");
    }

    sqlite3_finalize(stmt);
}

void Database::saveServiceOrder(const ServiceOrder& order) {
    if (sqlite3_exec(connection, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }

    
    try {
        insertOrderHeader(order);

        const auto rowId = sqlite3_last_insert_rowid(connection);
        if (!std::in_range<int>(rowId)) {
            throw std::overflow_error("Service order ID is out of range");
        }
        const int savedId = static_cast<int>(rowId);
        int workLine = 1;
        for (const Work& work : order.getWorks()) {
            insertOrderWork(savedId, workLine, work);
            ++workLine;
        }

        int materialLine = 1;
        for (const Material& material : order.getMaterials()) {
            insertOrderMaterial(savedId, materialLine, material);
            ++materialLine;
        }

        if (order.getStatus() == 1) {
    const char* sql = "UPDATE Cars SET mileage = MAX(mileage, ?) WHERE id = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }

    int result = sqlite3_bind_int(stmt, 1, order.getMileageAtVisit());
    if (result == SQLITE_OK) {
        result = sqlite3_bind_int(stmt, 2, order.getCarId());
    }
    if (result == SQLITE_OK) {
        result = sqlite3_step(stmt);
    }

    sqlite3_finalize(stmt);
    if (result != SQLITE_DONE) {
        throw std::runtime_error(sqlite3_errstr(result));
    }
    auto plans = findMaintenancePlansByCar(order.getCarId());
const auto history = findServiceHistory(order.getCarId());

for (auto& plan : plans) {
    const int workId = plan.getWorkId();
    if (!order.hasWork(workId)) continue;

    const ServiceOrder* latest = &order;
    for (const auto& visit : history) {
        if (!visit.hasWork(workId)) continue;

        if (visit.getVisitedDate() > latest->getVisitedDate() ||
            (visit.getVisitedDate() == latest->getVisitedDate() &&
             visit.getMileageAtVisit() > latest->getMileageAtVisit())) {
            latest = &visit;
        }
    }

    if (plan.updateAfterService(*latest)) {
        saveMaintenancePlan(plan);
    }
}
}

if (sqlite3_exec(connection, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK) {
    throw std::runtime_error(sqlite3_errmsg(connection));
}
    } catch (...) {
        sqlite3_exec(connection, "ROLLBACK", nullptr, nullptr, nullptr);
        throw;
    }
}

std::vector<ServiceOrder> Database::findServiceHistory(int carId) const {
    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, carId, customerName, serviceType, visitedDay, mileageAtVisit, isClosed FROM ServiceOrders WHERE carId = ? AND isClosed = 1 ORDER BY visitedDay, mileageAtVisit, id;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, carId);

    std::vector<ServiceOrder> orders;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int orderId = sqlite3_column_int(stmt, 0);
        int carId = sqlite3_column_int(stmt, 1);
        std::string customerName(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        std::string serviceType(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
        std::chrono::sys_days visitedDate{std::chrono::days{sqlite3_column_int(stmt, 4)}};
        int mileageAtVisit = sqlite3_column_int(stmt, 5);
        bool isClosed = sqlite3_column_int(stmt, 6) == 1;

        ServiceOrder order(orderId, customerName, serviceType, carId, visitedDate, mileageAtVisit);
        if (isClosed) {
            loadOrderWorks(order);
            loadOrderMaterials(order);
            order.close();
        }
        orders.push_back(order);
    }

    if (sqlite3_finalize(stmt) != SQLITE_OK) {
        throw std::runtime_error("Failed to finalize statement");
    }

    return orders;
}

void Database::loadOrderWorks(ServiceOrder& order) const {
    sqlite3_stmt* stmt;
    const char* sql = "SELECT lineNo, workId, workDescription, workCost FROM OrderWorks WHERE orderId = ? ORDER BY lineNo;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, order.getOrderId());

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int lineNo = sqlite3_column_int(stmt, 0);
        int workId = sqlite3_column_int(stmt, 1);
        std::string workDescription(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        int workCost = sqlite3_column_int(stmt, 3);

        Work work(workId, workDescription, workCost);
        order.addWork(work);
    }

    if (sqlite3_finalize(stmt) != SQLITE_OK) {
        throw std::runtime_error("Failed to finalize statement");
    }
}

void Database::loadOrderMaterials(ServiceOrder& order) const {
    sqlite3_stmt* stmt;
    const char* sql = "SELECT lineNo, materialId, materialName, materialCost FROM OrderMaterials WHERE orderId = ? ORDER BY lineNo;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, order.getOrderId());

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int lineNo = sqlite3_column_int(stmt, 0);
        int materialId = sqlite3_column_int(stmt, 1);
        std::string materialName(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        int materialCost = sqlite3_column_int(stmt, 3);

        Material material(materialId, materialName, materialCost);
        order.addMaterial(material);
    }

    if (sqlite3_finalize(stmt) != SQLITE_OK) {
        throw std::runtime_error("Failed to finalize statement");
    }
}


void Database::saveMaintenancePlan(const MaintenancePlan& plan) {
    sqlite3_stmt* stmt;

    const char* sql = R"sql(
    INSERT INTO MaintenancePlans
        (carId, workId, serviceType, dueMileage, dueDay, mileageInterval, timeIntervalDays)
    VALUES (?, ?, ?, ?, ?, ?, ?)
    ON CONFLICT (carId, workId) DO UPDATE SET
        serviceType      = excluded.serviceType,
        dueMileage       = excluded.dueMileage,
        dueDay           = excluded.dueDay,
        mileageInterval  = excluded.mileageInterval,
        timeIntervalDays = excluded.timeIntervalDays;
    )sql";


    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

    sqlite3_bind_int(stmt, 1, plan.getCarId());
    sqlite3_bind_int(stmt, 2, plan.getWorkId());
    sqlite3_bind_text(stmt, 3, plan.getServiceType().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, plan.getDueMileage());
    sqlite3_bind_int(stmt, 5, static_cast<int>(plan.getDueDate().time_since_epoch().count()));
    sqlite3_bind_int(stmt, 6, plan.getMileageInterval());
    sqlite3_bind_int(stmt, 7, static_cast<int>(plan.getTimeInterval().count()));

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Failed to execute statement");
    }

    sqlite3_finalize(stmt);
}

std::vector<Owner> Database::findAllOwners() const {
    sqlite3_stmt* stmt;
    const char* sql = "SELECT id, name, COALESCE(address, ''), COALESCE(phone, '') FROM Owners ORDER BY name, id;";

    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement");
    }

   
    std::vector<Owner> owners;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        std::string name(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        std::string adress(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        std::string phone(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));

        owners.emplace_back(id, name, adress, phone);
    }

    if (sqlite3_finalize(stmt) != SQLITE_OK) {
        throw std::runtime_error("Failed to finalize statement");
    }

    return owners;
}

void Database::updateCarMileage(int carId, int newMileage) {
    const char* sql =
        "UPDATE Cars SET mileage = ?1 WHERE id = ?2 AND mileage <= ?1";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(connection, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(connection));
    }

    int result = sqlite3_bind_int(stmt, 1, newMileage);
    if (result == SQLITE_OK) {
        result = sqlite3_bind_int(stmt, 2, carId);
    }
    if (result == SQLITE_OK) {
        result = sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);

    if (result != SQLITE_DONE) {
        throw std::runtime_error(sqlite3_errstr(result));
    }
    if (sqlite3_changes(connection) == 0) {
        throw std::runtime_error("Машина не найдена или новый пробег меньше текущего");
    }
}
