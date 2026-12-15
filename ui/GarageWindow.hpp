#pragma once

#include "../CarManagement.hpp"

#include <QComboBox>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QWidget>

// Shorten only the painted label. The dropdown and database keep the full text.
class GarageComboBox : public QComboBox {
protected:
    void paintEvent(QPaintEvent*) override;
    void showPopup() override;
};

class GarageWindow : public QWidget {
public:
    explicit GarageWindow(Database& database);

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    Database& db;
    QLabel brand;
    GarageComboBox owners, cars;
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
    QPushButton editOwnerButton{"Изменить"}, editCarButton{"Изменить"};
    QPushButton planButton{"Задать план ТО"}, mileageButton{"Обновить пробег"};
    QPushButton orderButton{"Оформить наряд"}, lastVisitButton, firstEntryButton;

    const Car* currentCar() const;
    void reloadCars(int selectId = 0);
    void refreshCard();
    void showSchedule();
    void reloadOwners(int selectedId = 0, int carId = 0);
    void ownerDialog(bool editing);
    void carDialog(bool editing);
    void updateMileage();
    void editPlan();
    void createOrder();
};
