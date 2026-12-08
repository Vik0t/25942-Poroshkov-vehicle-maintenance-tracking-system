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
    rightColumn.addWidget(&details);
    rightColumn.addWidget(&newOrderButton);

    layout.addWidget(&cars);
    layout.addLayout(&rightColumn, 1);

    for (const Car& car : db.findCarsByOwner(1)) {
        auto* item = new QListWidgetItem(
            QString::fromStdString(car.vehicleBrand + " " + car.model), &cars);
        item->setData(Qt::UserRole, car.getId());
        item->setData(Qt::UserRole + 1, car.mileage);
        item->setData(Qt::UserRole + 2, car.getOwnerId());
    }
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
                order.getOrderId(), order.visitedDate,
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

        for (const MaintenancePlan& plan : plans) {
            text += QString::fromStdString(std::format(
                "{} · {} км · {:%d.%m.%Y}\n",
                plan.getServiceType(), plan.getDueMileage(), plan.getDueDate()));
        }  
                details.setText(text);
    };
    QObject::connect(&cars, &QListWidget::currentItemChanged,
                 &details, refreshCard);

  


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


    
    
    
    if (cars.count() > 0) {
        cars.setCurrentRow(0);
    }
    window.show();
    return app.exec();
}
