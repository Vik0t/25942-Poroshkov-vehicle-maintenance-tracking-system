#pragma once
class Owner;
class Car;
class MaintenancePlan;
class ServiceOrder;
class Work;
class Material;
#include <string>
#include <optional>
#include <vector>


struct sqlite3;

class Database {
    sqlite3* connection = nullptr;

    void insertOrderHeader(const ServiceOrder& order);
    void insertOrderWork(int orderId, int lineNo, const Work& work);
    void insertOrderMaterial(int orderId, int lineNo, const Material& material);
    void loadOrderWorks(ServiceOrder& order) const;
    void loadOrderMaterials(ServiceOrder& order) const;

public:
    explicit Database(const std::string& filename);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void CreateTables();
    int addOwner(const Owner& owner);
    std::vector<Owner> findAllOwners() const;

    std::optional<Owner> findOwnerById(int ownerId) const;
    void addCar(const Car& car);
    std::vector<Car> findCarsByOwner(int ownerId) const;

    void updateCarMileage(int carId, int newMileage);

    bool carExists(int carId) const;
    bool serviceOrderExists(int orderId) const;

    void saveServiceOrder(const ServiceOrder& order);
    std::vector<ServiceOrder> findServiceHistory(int carId) const;

    void saveMaintenancePlan(const MaintenancePlan& plan);
    std::vector<MaintenancePlan> findMaintenancePlansByCar(int carId) const;
};
