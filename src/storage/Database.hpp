#pragma once

#include "domain/Car.hpp"
#include "domain/MaintenancePlan.hpp"
#include "domain/Owner.hpp"

#include <optional>
#include <string>
#include <vector>

struct sqlite3;

enum class CatalogKind { Work, Material };

struct CatalogItem {
    int id;
    std::string name;
    int defaultCost;
};

struct ScheduledService {
    int ownerId;
    std::string ownerName;
    std::string car;
    int mileage;
    MaintenancePlan plan;
};

class Database {
    sqlite3* connection = nullptr;

    int insertOrderHeader(const ServiceOrder& order);
    void insertOrderWork(int orderId, int lineNo, const Work& work);
    void insertOrderMaterial(int orderId, int lineNo, const Material& material);
    void updateAfterVisit(const ServiceOrder& order, int savedId);
    bool isLatestForWork(int carId, int workId, int orderId) const;
    void loadOrderWorks(ServiceOrder& order) const;
    void loadOrderMaterials(ServiceOrder& order) const;

public:
    explicit Database(const std::string& filename);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void CreateTables();
    std::vector<CatalogItem> findCatalog(CatalogKind kind) const;
    int addCatalogItem(CatalogKind kind, const std::string& name, int defaultCost);

    int addOwner(const Owner& owner);
    void updateOwner(const Owner& owner);
    std::vector<Owner> findAllOwners() const;
    std::optional<Owner> findOwnerById(int ownerId) const;

    int addCar(const Car& car);
    void updateCar(const Car& car);
    std::vector<Car> findCarsByOwner(int ownerId) const;
    void updateCarMileage(int carId, int newMileage);
    bool carExists(int carId) const;

    bool serviceOrderExists(int orderId) const;
    void saveServiceOrder(const ServiceOrder& order);
    std::vector<ServiceOrder> findServiceHistory(int carId) const;

    void saveMaintenancePlan(const MaintenancePlan& plan);
    std::vector<MaintenancePlan> findMaintenancePlansByCar(int carId) const;
    std::vector<ScheduledService> findAllServices() const;
};
