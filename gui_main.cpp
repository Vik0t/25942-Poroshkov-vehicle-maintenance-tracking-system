#include "CarManagement.hpp"
#include <QApplication>
#include <QListWidget>
#include <QWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <format>
#include <QPushButton>
#include <QVBoxLayout>
#include <QDialog>
#include <QFormLayout>
#include <QDateEdit>
#include <QSpinBox>
#include <QComboBox>
#include <vector>
#include <QMessageBox>
#include <algorithm>
#include <QLineEdit>
#include <limits>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Database db("service.db");
    db.CreateTables();

    QWidget window;
    window.setWindowTitle("Автомобили СТО");

    QHBoxLayout layout(&window);
    QListWidget cars;
    QLabel details("Выбери автомобиль");

    QPushButton newOrderButton("Оформить наряд");
    QVBoxLayout rightColumn;
    QComboBox ownerBox;
    QPushButton addOwnerButton("Добавить владельца");
    QPushButton addCarButton("Добавить машину");
    QPushButton planButton("Задать план ТО");
    QPushButton mileageButton("обновить пробег");


    rightColumn.addWidget(&ownerBox);
    rightColumn.addWidget(&addOwnerButton);
    rightColumn.addWidget(&addCarButton);
    rightColumn.addWidget(&mileageButton);
    rightColumn.addWidget(&planButton);
    rightColumn.addWidget(&details);
    rightColumn.addWidget(&newOrderButton);

    layout.addWidget(&cars);
    layout.addLayout(&rightColumn, 1);

       

   

    QObject::connect(&addOwnerButton, &QPushButton::clicked, &window, [&] {
    QDialog dialog(&window);
    dialog.setWindowTitle("Новый владелец");
    QFormLayout form(&dialog);

    QLineEdit name;
    QLineEdit address;
    QLineEdit phone;
    QPushButton saveButton("Сохранить");

    form.addRow("Имя", &name);
    form.addRow("Адрес", &address);
    form.addRow("Телефон", &phone);
    form.addRow(&saveButton);

    

    QObject::connect(&saveButton, &QPushButton::clicked, &dialog, [&] {
        const QString ownerName = name.text().trimmed();
        if (ownerName.isEmpty()) {
            QMessageBox::warning(&dialog, "Новый владелец", "Введи имя владельца");
            name.setFocus();
            return;
        }
    
        try {
            Owner owner(0, ownerName.toStdString(),
                        address.text().trimmed().toStdString(),
                        phone.text().trimmed().toStdString());
        
            const int ownerId = db.addOwner(owner);
            ownerBox.addItem(ownerName, ownerId);
            ownerBox.setCurrentIndex(ownerBox.count() - 1);
            dialog.accept();
        } catch (const std::exception& e) {
            QMessageBox::warning(&dialog, "Не удалось сохранить владельца",
                                 QString::fromUtf8(e.what()));
        }
    });

    dialog.exec();
    });

    auto refreshCard = [&](QListWidgetItem* item) {

  
        if (!item) {
            details.setText("Выбери автомобиль");
            return;
        }

        int carId = item->data(Qt::UserRole).toInt();
        auto history = db.findServiceHistory(carId);
        auto plans = db.findMaintenancePlansByCar(carId);

        QString text = item->text() + "\n\nИстория ТО\n";

        if (history.empty()) {
            text += "Закрытых нарядов пока нет\n";
        }

        for (const ServiceOrder& order : history) {
            text += QString::fromStdString(std::format(
                "№{} · {:%d.%m.%Y} · {} км · {}\n",
                order.getOrderId(), order.getVisitedDate(),
                order.getMileageAtVisit(), order.getServiceType()));
        
        for (const Work& work : order.getWorks()) {
            text += QString("  Работа: %1 — %2\n")
            .arg(QString::fromStdString(work.workDescription))
            .arg(work.workCost);
        }

        for (const Material& material : order.getMaterials()) {
            text += QString("  Расходник: %1 — %2\n")
                .arg(QString::fromStdString(material.materialName))
                .arg(material.materialCost);
        }}

        text += "\nПлановое ТО\n";
        if (plans.empty()) {
            text += "Плановых ТО пока нет";
        }

                const int mileage = item->data(Qt::UserRole + 1).toInt();
        const QDate date = QDate::currentDate();
        const std::chrono::sys_days today{
            std::chrono::year{date.year()} / date.month() / date.day()
        };

        for (const MaintenancePlan& plan : plans) {
            const char* status = plan.isDue(mileage, today)
                ? "Срок ТО наступил"
                : "По плану";

            text += QString::fromStdString(std::format(
                "{} · {} км · {:%d.%m.%Y} · {}\n",
                plan.getServiceType(), plan.getDueMileage(), plan.getDueDate(), status));
        }
        text += QString::fromStdString(std::format(
                "пробег: {} \n",
                mileage));
        details.setText(text);
    };
    QObject::connect(&cars, &QListWidget::currentItemChanged,
                 &details, refreshCard);
    
     QObject::connect(&mileageButton, &QPushButton::clicked, &window, [&] {
        auto* item = cars.currentItem();
        if (!item) return;

        const int carId = item->data(Qt::UserRole).toInt();
        const int currentMileage = item->data(Qt::UserRole + 1).toInt();

        QDialog dialog(&window);
        dialog.setWindowTitle("Обновить пробег");
        QFormLayout form(&dialog);

        QLineEdit newMileage;
        newMileage.setText(QString::number(currentMileage));
        QPushButton saveButton("Сохранить");
        form.addRow("Пробег, км", &newMileage);
        form.addRow(&saveButton);

        QObject::connect(&saveButton, &QPushButton::clicked, &dialog, [&] {
            bool ok = false;
            const int value = newMileage.text().trimmed().toInt(&ok);
            if (!ok || value < 0) {
                QMessageBox::warning(&dialog, "Пробег", "Введи целое число от нуля");
                return;
            }

            try {
                db.updateCarMileage(carId, value);
                item->setData(Qt::UserRole + 1, value);
                refreshCard(item);
                dialog.accept();
            } catch (const std::exception& e) {
                QMessageBox::warning(&dialog, "Не удалось сохранить пробег",
                                     QString::fromUtf8(e.what()));
            }
        });

        dialog.exec();
    });
    

    QObject::connect(&planButton, &QPushButton::clicked, &window, [&] {
    auto* item = cars.currentItem();
    if (!item) {
        QMessageBox::information(&window, "План ТО", "Сначала выбери машину");
        return;
    }
    const int carId = item->data(Qt::UserRole).toInt();

    QDialog dialog(&window);
    dialog.setWindowTitle("План ТО — " + item->text());
    QFormLayout form(&dialog);

    QComboBox work;
    work.addItem("Замена масла", 1);
    work.addItem("Замена фильтра салона", 2);

    QSpinBox dueMileage, kmInterval, daysInterval;
    dueMileage.setRange(0, 9'999'999);
    dueMileage.setValue(item->data(Qt::UserRole + 1).toInt());

    kmInterval.setRange(1, 1'000'000);
    kmInterval.setValue(10'000);
    daysInterval.setRange(1, 36'500);
    daysInterval.setValue(365);

    QDateEdit dueDate(QDate::currentDate().addDays(365));
    dueDate.setCalendarPopup(true);
    dueDate.setDisplayFormat("dd.MM.yyyy");

    form.addRow("Работа", &work);
    form.addRow("Следующее ТО на пробеге, км", &dueMileage);
    form.addRow("Дата следующего ТО", &dueDate);
    form.addRow("Интервал, км", &kmInterval);
    form.addRow("Интервал, дней", &daysInterval);

    QPushButton save("Сохранить план");
    form.addRow(&save);

    QObject::connect(&save, &QPushButton::clicked, &dialog, [&] {
    const QDate date = dueDate.date();
    const std::chrono::sys_days day{
        std::chrono::year{date.year()} / date.month() / date.day()
    };

    MaintenancePlan plan(
        carId, work.currentText().toStdString(),
        dueMileage.value(), day, work.currentData().toInt(),
        kmInterval.value(), std::chrono::days{daysInterval.value()}
    );

    try {
        db.saveMaintenancePlan(plan);
        dialog.accept();
    } catch (const std::exception& e) {
        QMessageBox::warning(&dialog, "Ошибка сохранения",
                             QString::fromUtf8(e.what()));
    }
    });

    if (dialog.exec() == QDialog::Accepted) {
        refreshCard(item);
    }
    });


    QObject::connect(&newOrderButton, &QPushButton::clicked, &window, [&] {
        auto* item = cars.currentItem();
        if (!item) return;

        QDialog dialog(&window);
        dialog.setWindowTitle("Новый наряд — " + item->text());
        QFormLayout form(&dialog);

        QDateEdit visitDate(QDate::currentDate());
        visitDate.setCalendarPopup(true);
        visitDate.setDisplayFormat("dd.MM.yyyy");

        QSpinBox mileage;
        mileage.setRange(0, 9'999'999);
        mileage.setValue(item->data(Qt::UserRole + 1).toInt());
        mileage.setSuffix(" км");

        form.addRow("Дата визита", &visitDate);
        form.addRow("Пробег", &mileage);
        QComboBox workType;
        workType.addItem("Замена масла", 1);
        workType.addItem("Замена фильтра салона", 2);

        QSpinBox workCost;
        workCost.setRange(0, 1'000'000);
        workCost.setValue(50);

        QPushButton addWork("Добавить работу");
        QListWidget workList;
        std::vector<Work> selectedWorks;

        QPushButton addMaterial("Добавить материал");
        QListWidget materialList;
        std::vector<Material> selectedMaterials;

        QComboBox materialType;
        materialType.addItem("Моторное масло", 1);
        materialType.addItem("Салонный фильтр", 2);
            
        QSpinBox materialCost;
        materialCost.setRange(0, 1'000'000);
        materialCost.setValue(30);

        form.addRow("Работа", &workType);
        form.addRow("Стоимость", &workCost);
        form.addRow(&addWork);
        form.addRow("Добавленные работы", &workList);
        form.addRow("Расходник", &materialType);
        form.addRow("Стоимость расходника", &materialCost);
        form.addRow(&addMaterial);
        form.addRow("Добавленные материалы", &materialList);

        QObject::connect(&addWork, &QPushButton::clicked, &dialog, [&] {
            selectedWorks.emplace_back(
                workType.currentData().toInt(),
                workType.currentText().toStdString(),
                workCost.value()
            );
        
            workList.addItem(QString("%1 — %2")
                .arg(workType.currentText())
                .arg(workCost.value()));
            });

            QPushButton saveButton("Сохранить наряд");
            form.addRow(&saveButton);

            QObject::connect(&addMaterial, &QPushButton::clicked, &dialog, [&] {
            const QString name = materialType.currentText();
            const int cost = materialCost.value();
                    
            selectedMaterials.emplace_back(materialType.currentData().toInt(),
                                           name.toStdString(), cost);
            materialList.addItem(QString("%1 — %2").arg(name).arg(cost));
        });

            QObject::connect(&saveButton, &QPushButton::clicked, &dialog, [&] {
                if (selectedWorks.empty()) {
                    QMessageBox::warning(&dialog, "Наряд", "Добавь хотя бы одну работу");
                    return;
                }
            
                try {
                    auto owner = db.findOwnerById(item->data(Qt::UserRole + 2).toInt());
                    if (!owner) {
                        QMessageBox::warning(&dialog, "Наряд", "Владелец не найден");
                        return;
                    }
                
                    const QDate date = visitDate.date();
                    std::chrono::sys_days day{
                        std::chrono::year{date.year()} / date.month() / date.day()
                    };
                
                    const int carId = item->data(Qt::UserRole).toInt();
                    ServiceOrder order(0, owner->getOwnerName(), "Техническое обслуживание",
                                       carId, day, mileage.value());
                
                    for (const Work& work : selectedWorks) {
                        order.addWork(work);
                    }
                    for (const Material& material : selectedMaterials) {
                        order.addMaterial(material);
                    }
                    order.close();
                    db.saveServiceOrder(order);
                
                    const int oldMileage = item->data(Qt::UserRole + 1).toInt();
                    item->setData(Qt::UserRole + 1, std::max(oldMileage, mileage.value()));
                    dialog.accept();
                } catch (const std::exception& e) {
                    QMessageBox::warning(&dialog, "Не удалось сохранить наряд",
                                         QString::fromUtf8(e.what()));
                }
        });
            if (dialog.exec() == QDialog::Accepted) {
        refreshCard(item);
        }
    });


    auto reloadCars = [&] {
    cars.clear();
    if (ownerBox.currentIndex() < 0) return;

    const int ownerId = ownerBox.currentData().toInt();
    for (const Car& car : db.findCarsByOwner(ownerId)) {
        auto* item = new QListWidgetItem(
            QString::fromStdString(car.vehicleBrand + " " + car.model), &cars);
        item->setData(Qt::UserRole, car.getId());
        item->setData(Qt::UserRole + 1, car.mileage);
        item->setData(Qt::UserRole + 2, car.getOwnerId());
    }

    if (cars.count() > 0) cars.setCurrentRow(0);
    else details.setText("У владельца пока нет машин");
    };

    QObject::connect(&ownerBox, &QComboBox::currentIndexChanged,
                 &window, reloadCars);
    
    
    QObject::connect(&addCarButton, &QPushButton::clicked, &window, [&] {
    if (ownerBox.currentIndex() < 0) {
        QMessageBox::information(&window, "Новая машина",
                                 "Сначала добавь или выбери владельца");
        return;
    }
    const int ownerId = ownerBox.currentData().toInt();

    QDialog dialog(&window);
    dialog.setWindowTitle("Новая машина — " + ownerBox.currentText());
    QFormLayout form(&dialog);

    QLineEdit plate, brand, model;
    QSpinBox year, mileage, price;
    year.setRange(1, 9999);
    year.setValue(QDate::currentDate().year());
    mileage.setRange(0, 9'999'999);
    price.setRange(0, std::numeric_limits<int>::max());

    form.addRow("Госномер", &plate);
    form.addRow("Марка", &brand);
    form.addRow("Модель", &model);
    form.addRow("Год", &year);
    form.addRow("Пробег, км", &mileage);
    form.addRow("Цена", &price);

    QPushButton save("Сохранить");
    form.addRow(&save);

    QObject::connect(&save, &QPushButton::clicked, &dialog, [&] {
        const QString number = plate.text().trimmed();
        const QString make = brand.text().trimmed();
        const QString carModel = model.text().trimmed();

        if (number.isEmpty() || make.isEmpty() || carModel.isEmpty()) {
            QMessageBox::warning(&dialog, "Новая машина",
                                 "Введи госномер, марку и модель");
            return;
        }

        try {
            Car car(0, ownerId, number.toStdString(), make.toStdString(),
                    carModel.toStdString(), year.value(), mileage.value(), price.value());
            db.addCar(car);
            dialog.accept();
        } catch (const std::exception& e) {
            QMessageBox::warning(&dialog, "Не удалось сохранить машину",
                                 QString::fromUtf8(e.what()));
        }
    });

    if (dialog.exec() == QDialog::Accepted) {
        reloadCars();
    }
    });

    for (const Owner& owner : db.findAllOwners()) {
    ownerBox.addItem(QString::fromStdString(owner.getOwnerName()),
                     owner.getOwnerId());
    }

    window.show();
    return app.exec();
}
