#pragma once

#include "../CarManagement.hpp"

#include <QComboBox>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QWidget>

class GarageWindow : public QWidget {
public:
    explicit GarageWindow(Database& database);

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    Database& db;
    QComboBox owners, cars;
    std::vector<Car> ownerCars;
    const QPixmap emptyGarage{":/garage/garage.jpg"};
    QPixmap scene = emptyGarage;
    QString vehicleResource;
    QLabel vehicleCaption;
    QString make, model;
    QLabel odometer;
    QTabWidget sections;
    QScrollArea plansPage, historyPage;
    QPushButton addOwnerButton{"+"}, addCarButton{"+"};
    QPushButton planButton{"Задать план ТО"}, mileageButton{"Обновить пробег"};
    QPushButton orderButton{"Оформить наряд"}, lastVisitButton, firstEntryButton;

    const Car* currentCar() const;
    void reloadCars(int selectId = 0);
    void refreshCard();
    void addOwner();
    void addCar();
    void updateMileage();
    void editPlan();
    void createOrder();
};
