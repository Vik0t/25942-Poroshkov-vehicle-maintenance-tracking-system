#include "GarageWindow.hpp"

#include <QDateEdit>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QSpinBox>
#include <algorithm>
#include <limits>

namespace {
std::chrono::sys_days toDay(QDate date) {
    return std::chrono::sys_days{std::chrono::year{date.year()} / date.month() / date.day()};
}

void workChoices(QComboBox& box) {
    box.addItem("Замена масла", 1);
    box.addItem("Замена фильтра салона", 2);
}

void setupDate(QDateEdit& field) {
    field.setDisplayFormat("dd.MM.yyyy");
    field.setCalendarPopup(true);
}

void showError(QDialog& dialog, const std::exception& error) {
    QMessageBox::warning(&dialog, "Не удалось сохранить", QString::fromUtf8(error.what()));
}
}

void GarageWindow::addOwner() {
    QDialog dialog(this);
    dialog.setWindowTitle("Новый владелец");
    QFormLayout form(&dialog);
    QLineEdit name, address, phone;
    QPushButton save("Сохранить");
    form.addRow("Имя", &name);
    form.addRow("Адрес", &address);
    form.addRow("Телефон", &phone);
    form.addRow(&save);

    connect(&save, &QPushButton::clicked, &dialog, [&] {
        const auto fullName = name.text().trimmed();
        if (fullName.isEmpty()) {
            QMessageBox::warning(&dialog, "Новый владелец", "Введи имя владельца");
            name.setFocus();
            return;
        }
        try {
            Owner owner(0, fullName.toStdString(), address.text().trimmed().toStdString(),
                        phone.text().trimmed().toStdString());
            const int id = db.addOwner(owner);
            owners.addItem(fullName, id);
            owners.setCurrentIndex(owners.count() - 1);
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    dialog.exec();
}

void GarageWindow::addCar() {
    if (owners.currentIndex() < 0) return;
    const int ownerId = owners.currentData().toInt();
    QDialog dialog(this);
    dialog.setWindowTitle("Новая машина — " + owners.currentText());
    QFormLayout form(&dialog);
    QLineEdit plate, brand, modelField;
    QSpinBox year, mileage, price;
    year.setRange(1, 9999);
    year.setValue(QDate::currentDate().year());
    mileage.setRange(0, 9'999'999);
    price.setRange(0, std::numeric_limits<int>::max());
    form.addRow("Госномер", &plate);
    form.addRow("Марка", &brand);
    form.addRow("Модель", &modelField);
    form.addRow("Год", &year);
    form.addRow("Пробег, км", &mileage);
    form.addRow("Цена", &price);
    QPushButton save("Сохранить");
    form.addRow(&save);
    int newId = 0;

    connect(&save, &QPushButton::clicked, &dialog, [&] {
        const auto number = plate.text().trimmed();
        const auto make = brand.text().trimmed();
        const auto model = modelField.text().trimmed();
        if (number.isEmpty() || make.isEmpty() || model.isEmpty()) {
            QMessageBox::warning(&dialog, "Новая машина", "Введи госномер, марку и модель");
            return;
        }
        try {
            newId = db.addCar(Car(0, ownerId, number.toStdString(), make.toStdString(),
                                  model.toStdString(), year.value(), mileage.value(), price.value()));
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    if (dialog.exec() == QDialog::Accepted) reloadCars(newId);
}

void GarageWindow::updateMileage() {
    const auto* car = currentCar();
    if (!car) return;
    const int id = car->getId();
    QDialog dialog(this);
    dialog.setWindowTitle("Обновить пробег");
    QFormLayout form(&dialog);
    QLineEdit mileage(QString::number(car->mileage));
    QPushButton save("Сохранить");
    form.addRow("Пробег, км", &mileage);
    form.addRow(&save);
    connect(&save, &QPushButton::clicked, &dialog, [&] {
        bool valid;
        const int value = mileage.text().trimmed().toInt(&valid);
        if (!valid || value < 0) {
            QMessageBox::warning(&dialog, "Пробег", "Введи целое число от нуля");
            return;
        }
        try {
            db.updateCarMileage(id, value);
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    if (dialog.exec() == QDialog::Accepted) reloadCars(id);
}

void GarageWindow::editPlan() {
    const auto* car = currentCar();
    if (!car) return;
    QDialog dialog(this);
    dialog.setWindowTitle("План ТО — " + cars.currentText());
    QFormLayout form(&dialog);
    QComboBox work;
    workChoices(work);
    QSpinBox dueMileage, kmInterval, daysInterval;
    dueMileage.setRange(0, 9'999'999);
    kmInterval.setRange(1, 1'000'000);
    daysInterval.setRange(1, 36'500);
    QDateEdit dueDate;
    setupDate(dueDate);
    std::vector<MaintenancePlan> plans;
    try {
        plans = db.findMaintenancePlansByCar(car->getId());
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Не удалось загрузить планы", QString::fromUtf8(e.what()));
        return;
    }
    auto fill = [&] {
        dueMileage.setValue(car->mileage);
        dueDate.setDate(QDate::currentDate().addDays(365));
        kmInterval.setValue(10000);
        daysInterval.setValue(365);
        for (const auto& plan : plans) {
            if (plan.getWorkId() == work.currentData().toInt()) {
                dueMileage.setValue(plan.getDueMileage());
                dueDate.setDate(QDate(1970, 1, 1).addDays(plan.getDueDate().time_since_epoch().count()));
                kmInterval.setValue(plan.getMileageInterval());
                daysInterval.setValue(static_cast<int>(plan.getTimeInterval().count()));
                break;
            }
        }
    };
    connect(&work, &QComboBox::currentIndexChanged, &dialog, fill);
    fill();
    form.addRow("Работа", &work);
    form.addRow("Следующее ТО на пробеге, км", &dueMileage);
    form.addRow("Дата следующего ТО", &dueDate);
    form.addRow("Интервал, км", &kmInterval);
    form.addRow("Интервал, дней", &daysInterval);
    QPushButton save("Сохранить план");
    form.addRow(&save);

    connect(&save, &QPushButton::clicked, &dialog, [&] {
        try {
            MaintenancePlan plan(car->getId(), work.currentText().toStdString(), dueMileage.value(),
                                 toDay(dueDate.date()), work.currentData().toInt(), kmInterval.value(),
                                 std::chrono::days{daysInterval.value()});
            db.saveMaintenancePlan(plan);
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    if (dialog.exec() == QDialog::Accepted) {
        refreshCard();
        sections.setCurrentIndex(0);
    }
}

void GarageWindow::createOrder() {
    const auto* car = currentCar();
    if (!car) return;
    const int id = car->getId();
    QDialog dialog(this);
    dialog.setWindowTitle("Новый наряд — " + cars.currentText());
    QFormLayout form(&dialog);
    QDateEdit date(QDate::currentDate());
    setupDate(date);
    QSpinBox mileage, workCost, materialCost;
    mileage.setRange(0, 9'999'999);
    mileage.setValue(car->mileage);
    mileage.setSuffix(" км");
    QComboBox work, material;
    workChoices(work);
    material.addItem("Моторное масло", 1);
    material.addItem("Салонный фильтр", 2);
    workCost.setRange(0, 1'000'000);
    materialCost.setRange(0, 1'000'000);
    workCost.setValue(50);
    materialCost.setValue(30);
    QPushButton addWork("Добавить работу"), addMaterial("Добавить материал"), save("Сохранить наряд");
    QListWidget workList, materialList;
    workList.setFixedHeight(57);
    materialList.setFixedHeight(57);
    std::vector<Work> works;
    std::vector<Material> materials;
    form.addRow("Дата визита", &date);
    form.addRow("Пробег", &mileage);
    form.addRow("Работа", &work);
    form.addRow("Стоимость работы", &workCost);
    form.addRow(&addWork);
    form.addRow("Добавленные работы", &workList);
    form.addRow("Расходник", &material);
    form.addRow("Стоимость расходника", &materialCost);
    form.addRow(&addMaterial);
    form.addRow("Добавленные материалы", &materialList);
    form.addRow(&save);
    connect(&addWork, &QPushButton::clicked, &dialog, [&] {
        works.emplace_back(work.currentData().toInt(), work.currentText().toStdString(), workCost.value());
        workList.addItem(QString("%1 — %2").arg(work.currentText()).arg(workCost.value()));
    });
    connect(&addMaterial, &QPushButton::clicked, &dialog, [&] {
        materials.emplace_back(material.currentData().toInt(), material.currentText().toStdString(), materialCost.value());
        materialList.addItem(QString("%1 — %2").arg(material.currentText()).arg(materialCost.value()));
    });
    connect(&save, &QPushButton::clicked, &dialog, [&] {
        if (works.empty()) {
            QMessageBox::warning(&dialog, "Наряд", "Добавь хотя бы одну работу");
            return;
        }
        try {
            const auto owner = db.findOwnerById(car->getOwnerId());
            if (!owner) {
                QMessageBox::warning(&dialog, "Наряд", "Не удалось найти владельца");
                return;
            }
            ServiceOrder order(0, owner->getOwnerName(), "Техническое обслуживание",
                               id, toDay(date.date()), mileage.value());
            for (const Work& entry : works) order.addWork(entry);
            for (const Material& entry : materials) order.addMaterial(entry);
            order.close();
            db.saveServiceOrder(order);
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    if (dialog.exec() == QDialog::Accepted) {
        reloadCars(id);
        sections.setCurrentIndex(1);
    }
}
