#include "ui/GarageWindow.hpp"
#include "DemoData.hpp"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QIcon>
#include <QMessageBox>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setWindowIcon(QIcon(":/garage/wheel-badge.png"));
    QFontDatabase::addApplicationFont(":/garage/Exo2-Italic.ttf");
    QFile theme(":/garage/garage.qss");
    if (theme.open(QIODevice::ReadOnly)) {
        app.setStyleSheet(QString::fromUtf8(theme.readAll()));
    }
    try {
        const bool demo = app.arguments().contains("--demo");
        Database db(demo ? "demo.db" : "service.db");
        db.CreateTables();
        if (demo) prepareDemo(db);
        GarageWindow window(db);
        if (demo) window.setWindowTitle("Журнал СТО — демонстрация");
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Не удалось открыть журнал", QString::fromUtf8(error.what()));
        return 1;
    }
}
