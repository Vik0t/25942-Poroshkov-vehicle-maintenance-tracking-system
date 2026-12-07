#include "CarManagement.hpp"
#include <QApplication>
#include <QListWidget>
#include <QWidget>
#include <QHBoxLayout>
#include <QLabel>




int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Database db("service.db");
    db.CreateTables();

    QWidget window;
    window.setWindowTitle("Автомобили СТО");

    QHBoxLayout layout(&window);
    QListWidget cars;
    QLabel details("Выбери автомобиль");

    layout.addWidget(&cars);
    layout.addWidget(&details, 1);

    for (const Car& car : db.findCarsByOwner(1)) {
        auto* item = new QListWidgetItem(
            QString::fromStdString(car.vehicleBrand + " " + car.model), &cars);
        item->setData(Qt::UserRole, car.getId());
    }
    
    QObject::connect(&cars, &QListWidget::currentItemChanged, &details,
    [&](QListWidgetItem* item, QListWidgetItem*) {
        if (!item) {
            details.setText("Выбери автомобиль");
            return;
        }

        int carId = item->data(Qt::UserRole).toInt();
        auto history = db.findServiceHistory(carId);
        auto plans = db.findMaintenancePlansByCar(carId);

        details.setText(QString("%1\nЗакрытых нарядов: %2\nПланов ТО: %3")
            .arg(item->text())
            .arg(history.size())
            .arg(plans.size()));
    });
    
    
    if (cars.count() > 0) {
        cars.setCurrentRow(0);
    }
    window.show();
    return app.exec();
}