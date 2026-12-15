#include "Database.hpp"
#include <sqlite3.h>
#include <stdexcept>
#include "Owner.hpp"
#include "Car.hpp"
#include <utility>

namespace {
class Statement {
    sqlite3* db;
    sqlite3_stmt* statement = nullptr;

    void check(int result) const {
        if (result != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
    }

public:
    Statement(sqlite3* db, const char* sql) : db(db) {
        check(sqlite3_prepare_v2(db, sql, -1, &statement, nullptr));
    }
    ~Statement() { sqlite3_finalize(statement); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    void bind(int index, int value) {
        check(sqlite3_bind_int(statement, index, value));
    }

    void bind(int index, const std::string& value) {
        check(sqlite3_bind_text(statement, index, value.c_str(), -1, SQLITE_TRANSIENT));
    }

    bool next() {
        const int result = sqlite3_step(statement);
        if (result == SQLITE_ROW) return true;
        if (result == SQLITE_DONE) return false;
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    int number(int column) const { return sqlite3_column_int(statement, column); }

    std::string text(int column) const {
        return reinterpret_cast<const char*>(sqlite3_column_text(statement, column));
    }
};

MaintenancePlan readPlan(const Statement& row) {
    const std::chrono::sys_days dueDate{std::chrono::days{row.number(3)}};
    return MaintenancePlan(row.number(0), row.text(1), row.number(2), dueDate,
                           row.number(4), row.number(5), std::chrono::days{row.number(6)});
}
}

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
        CREATE TABLE IF NOT EXISTS WorkCatalog (
            id INTEGER PRIMARY KEY,
            name TEXT NOT NULL COLLATE NOCASE UNIQUE,
            defaultCost INTEGER NOT NULL CHECK (defaultCost BETWEEN 0 AND 1000000)
        );
        CREATE TABLE IF NOT EXISTS MaterialCatalog (
            id INTEGER PRIMARY KEY,
            name TEXT NOT NULL COLLATE NOCASE UNIQUE,
            defaultCost INTEGER NOT NULL CHECK (defaultCost BETWEEN 0 AND 1000000)
        );

        -- IDs 1 and 2 were already used by the original Qt dropdowns.
        INSERT OR IGNORE INTO WorkCatalog VALUES
            (1, 'Замена масла', 50), (2, 'Замена фильтра салона', 50);
        INSERT OR IGNORE INTO MaterialCatalog VALUES
            (1, 'Моторное масло', 30), (2, 'Салонный фильтр', 30);

        INSERT OR IGNORE INTO WorkCatalog
            SELECT workId, workDescription, workCost FROM OrderWorks WHERE workId > 2;
        INSERT OR IGNORE INTO WorkCatalog
            SELECT workId, serviceType, 0 FROM MaintenancePlans WHERE workId > 2;
        INSERT OR IGNORE INTO MaterialCatalog
            SELECT materialId, materialName, materialCost FROM OrderMaterials WHERE materialId > 2;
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

std::vector<CatalogItem> Database::findCatalog(CatalogKind kind) const {
    const char* sql = kind == CatalogKind::Work
        ? "SELECT id, name, defaultCost FROM WorkCatalog ORDER BY id"
        : "SELECT id, name, defaultCost FROM MaterialCatalog ORDER BY id";
    Statement query(connection, sql);
    std::vector<CatalogItem> items;
    while (query.next()) {
        items.push_back({query.number(0), query.text(1), query.number(2)});
    }
    return items;
}

int Database::addCatalogItem(CatalogKind kind, const std::string& name, int defaultCost) {
    if (name.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Введите название");
    }
    const char* sql = kind == CatalogKind::Work
        ? "INSERT INTO WorkCatalog (name, defaultCost) VALUES (?, ?)"
        : "INSERT INTO MaterialCatalog (name, defaultCost) VALUES (?, ?)";
    Statement insert(connection, sql);
    insert.bind(1, name);
    insert.bind(2, defaultCost);
    insert.next();
    const auto id = sqlite3_last_insert_rowid(connection);
    if (!std::in_range<int>(id)) throw std::overflow_error("Catalog ID is out of range");
    return static_cast<int>(id);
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

void Database::updateOwner(const Owner& owner) {
    if (owner.getOwnerName().find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::runtime_error("Укажите имя владельца");
    }
    Statement update(connection, "UPDATE Owners SET name = ?, address = ?, phone = ? WHERE id = ?");
    update.bind(1, owner.getOwnerName());
    update.bind(2, owner.ownerAddress);
    update.bind(3, owner.ownerPhone);
    update.bind(4, owner.getOwnerId());
    update.next();
    if (sqlite3_changes(connection) == 0) throw std::runtime_error("Владелец не найден");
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
    Statement query(connection, R"sql(
        SELECT carId, serviceType, dueMileage, dueDay, workId, mileageInterval, timeIntervalDays
        FROM MaintenancePlans WHERE carId = ? ORDER BY workId
    )sql");
    query.bind(1, carId);
    std::vector<MaintenancePlan> plans;
    while (query.next()) plans.push_back(readPlan(query));
    return plans;
}

std::vector<ScheduledService> Database::findAllServices() const {
    Statement query(connection, R"sql(
        SELECT p.carId, p.serviceType, p.dueMileage, p.dueDay, p.workId,
               p.mileageInterval, p.timeIntervalDays, o.id, o.name,
               c.brand || ' ' || c.model || ' · ' || c.plateNumber, c.mileage
        FROM MaintenancePlans p
        JOIN Cars c ON c.id = p.carId
        JOIN Owners o ON o.id = c.ownerId
        ORDER BY p.dueDay, p.dueMileage - c.mileage, p.carId, p.workId
    )sql");
    std::vector<ScheduledService> entries;
    while (query.next()) {
        entries.push_back({query.number(7), query.text(8), query.text(9), query.number(10), readPlan(query)});
    }
    return entries;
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

void Database::updateCar(const Car& car) {
    for (const auto* field : {&car.plateNumber, &car.vehicleBrand, &car.model}) {
        if (field->find_first_not_of(" \t\r\n") == std::string::npos) {
            throw std::runtime_error("Укажите госномер, марку и модель");
        }
    }
    if (car.mileage < 0 || car.price < 0 || car.year < 1 || car.year > 9999) {
        throw std::runtime_error("Проверьте год выпуска, пробег и цену");
    }
    // Keep the car ID and check the odometer in the same statement as the edit.
    Statement update(connection, R"sql(
        UPDATE Cars SET ownerId = ?, plateNumber = ?, brand = ?, model = ?,
                        year = ?, mileage = ?, price = ?
        WHERE id = ? AND mileage <= ?
    )sql");
    update.bind(1, car.getOwnerId());
    update.bind(2, car.getPlateNumber());
    update.bind(3, car.vehicleBrand);
    update.bind(4, car.model);
    update.bind(5, car.year);
    update.bind(6, car.mileage);
    update.bind(7, car.price);
    update.bind(8, car.getId());
    update.bind(9, car.mileage);
    update.next();
    if (sqlite3_changes(connection) == 0) {
        throw std::runtime_error("Машина не найдена или новый пробег меньше текущего");
    }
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

bool Database::isLatestForWork(int carId, int workId, int orderId) const {
    Statement query(connection, R"sql(
        SELECT o.id
        FROM ServiceOrders o
        JOIN OrderWorks w ON w.orderId = o.id
        WHERE o.carId = ? AND w.workId = ? AND o.isClosed = 1
        ORDER BY o.visitedDay DESC, o.mileageAtVisit DESC, o.id DESC
        LIMIT 1
    )sql");
    query.bind(1, carId);
    query.bind(2, workId);
    return query.next() && query.number(0) == orderId;
}

void Database::updateAfterVisit(const ServiceOrder& order, int savedId) {
    Statement mileage(connection, "UPDATE Cars SET mileage = MAX(mileage, ?) WHERE id = ?");
    mileage.bind(1, order.getMileageAtVisit());
    mileage.bind(2, order.getCarId());
    mileage.next();

    // A backdated entry must preserve a mechanic's manual adjustment of the next service.
    for (auto& plan : findMaintenancePlansByCar(order.getCarId())) {
        if (order.hasWork(plan.getWorkId()) &&
            isLatestForWork(order.getCarId(), plan.getWorkId(), savedId)) {
            plan.updateAfterService(order);
            saveMaintenancePlan(plan);
        }
    }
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
            insertOrderWork(savedId, workLine++, work);
        }

        int materialLine = 1;
        for (const Material& material : order.getMaterials()) {
            insertOrderMaterial(savedId, materialLine++, material);
        }

        if (order.getStatus() == 1) {
            updateAfterVisit(order, savedId);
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
    Statement query(connection, R"sql(
        SELECT id, customerName, serviceType, visitedDay, mileageAtVisit
        FROM ServiceOrders
        WHERE carId = ? AND isClosed = 1
        ORDER BY visitedDay, mileageAtVisit, id
    )sql");
    query.bind(1, carId);

    std::vector<ServiceOrder> orders;
    while (query.next()) {
        const std::chrono::sys_days visitedDate{std::chrono::days{query.number(3)}};
        auto& order = orders.emplace_back(query.number(0), query.text(1), query.text(2),
                                          carId, visitedDate, query.number(4));
        loadOrderWorks(order);
        loadOrderMaterials(order);
        order.close();
    }
    return orders;
}

void Database::loadOrderWorks(ServiceOrder& order) const {
    Statement query(connection, "SELECT workId, workDescription, workCost FROM OrderWorks "
                                "WHERE orderId = ? ORDER BY lineNo");
    query.bind(1, order.getOrderId());
    while (query.next()) {
        order.addWork(Work(query.number(0), query.text(1), query.number(2)));
    }
}

void Database::loadOrderMaterials(ServiceOrder& order) const {
    Statement query(connection, "SELECT materialId, materialName, materialCost FROM OrderMaterials "
                                "WHERE orderId = ? ORDER BY lineNo");
    query.bind(1, order.getOrderId());
    while (query.next()) {
        order.addMaterial(Material(query.number(0), query.text(1), query.number(2)));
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
