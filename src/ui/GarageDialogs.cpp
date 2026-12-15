#include "GarageWindow.hpp"

#include <QCalendarWidget>
#include <QDateEdit>
#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QScreen>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTextCharFormat>
#include <algorithm>
#include <limits>

namespace {
std::chrono::sys_days toDay(QDate date) {
    return std::chrono::sys_days{std::chrono::year{date.year()} / date.month() / date.day()};
}

void setupDate(QDateEdit& field) {
    field.setLocale(QLocale(QLocale::Russian, QLocale::Russia));
    field.setDisplayFormat("dd.MM.yyyy");
    field.setCalendarPopup(true);
    auto* calendar = field.calendarWidget();
    calendar->setFirstDayOfWeek(Qt::Monday);
    calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    QTextCharFormat header;
    header.setBackground(QColor("#393640"));
    header.setForeground(QColor("#f0eef2"));
    calendar->setHeaderTextFormat(header);
    QTextCharFormat weekend;
    weekend.setForeground(QColor("#ffb392"));
    calendar->setWeekdayTextFormat(Qt::Saturday, weekend);
    calendar->setWeekdayTextFormat(Qt::Sunday, weekend);
}

void setupForm(QFormLayout& form, int width) {
    form.parentWidget()->setMinimumWidth(width);
    form.setContentsMargins(18, 15, 18, 16);
    form.setHorizontalSpacing(14);
    form.setVerticalSpacing(8);
    form.setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form.setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}

void addFormActions(QFormLayout& form, QPushButton& save, QLabel* summary = nullptr) {
    auto* dialog = qobject_cast<QDialog*>(form.parentWidget());
    auto* row = new QHBoxLayout;
    row->setSpacing(9);
    row->setContentsMargins(0, 5, 0, 0);
    if (summary) row->addWidget(summary);
    row->addStretch();
    auto* cancel = new QPushButton("Отмена");
    cancel->setAutoDefault(false);
    QObject::connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);
    save.setObjectName("save");
    save.setDefault(true);
    row->addWidget(cancel);
    row->addWidget(&save);
    form.addRow(row);
}

void showError(QDialog& dialog, const std::exception& error) {
    QMessageBox::warning(&dialog, "Не удалось сохранить", QString::fromUtf8(error.what()));
}

void appendChoice(QComboBox& box, const CatalogItem& item) {
    box.addItem(QString::fromStdString(item.name), item.id);
    box.setItemData(box.count() - 1, item.defaultCost, Qt::UserRole + 1);
}

void addCatalogItem(Database& db, CatalogKind kind, QComboBox& box) {
    QDialog dialog(&box);
    dialog.setWindowTitle(kind == CatalogKind::Work ? "Новая работа" : "Новый расходник");
    QFormLayout form(&dialog);
    setupForm(form, 440);
    QLineEdit name;
    name.setMaxLength(100);
    QSpinBox price;
    price.setRange(0, 1'000'000);
    QPushButton save("Добавить в справочник");
    save.setEnabled(false);
    QObject::connect(&name, &QLineEdit::textChanged, &save, [&](const QString& text) {
        save.setEnabled(!text.trimmed().isEmpty());
    });
    form.addRow("Название", &name);
    form.addRow("Обычная стоимость", &price);
    addFormActions(form, save);
    QObject::connect(&save, &QPushButton::clicked, &dialog, [&] {
        const QString title = name.text().simplified();
        const int existing = box.findText(title, Qt::MatchFixedString);
        if (existing >= 0) {
            QMessageBox::information(&dialog, "Справочник", "Такая позиция уже есть. Она выбрана в списке.");
            box.setCurrentIndex(existing);
            dialog.accept();
            return;
        }
        try {
            const auto text = title.toStdString();
            const int id = db.addCatalogItem(kind, text, price.value());
            appendChoice(box, {id, text, price.value()});
            box.setCurrentIndex(box.count() - 1);
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    dialog.exec();
}

bool addCatalogRow(QFormLayout& form, Database& db, CatalogKind kind, QComboBox& box,
                   QSpinBox* cost = nullptr) {
    try {
        for (const auto& item : db.findCatalog(kind)) appendChoice(box, item);
    } catch (const std::exception& e) {
        QMessageBox::warning(form.parentWidget(), "Не удалось загрузить справочник", QString::fromUtf8(e.what()));
        return false;
    }
    const bool work = kind == CatalogKind::Work;
    auto* add = new QPushButton("+");
    add->setToolTip(work ? "Новая работа" : "Новый расходник");
    add->setAccessibleName(add->toolTip());
    add->setAutoDefault(false);
    add->setFixedWidth(32);
    box.setObjectName(work ? "workChoice" : "materialChoice");
    box.setAccessibleName(work ? "Работа" : "Расходник");
    box.setToolTip(box.currentText());
    QObject::connect(&box, &QComboBox::currentTextChanged, &box, &QComboBox::setToolTip);
    box.setMinimumContentsLength(18);
    box.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    auto* row = new QHBoxLayout;
    row->setSpacing(6);
    row->addWidget(&box, 1);
    row->addWidget(add);
    form.addRow(work ? "Работа" : "Расходник", row);
    QObject::connect(add, &QPushButton::clicked, &box, [&db, &box, kind] {
        addCatalogItem(db, kind, box);
    });
    if (cost) {
        cost->setRange(0, 1'000'000);
        auto fillCost = [&box, cost] { cost->setValue(box.currentData(Qt::UserRole + 1).toInt()); };
        QObject::connect(&box, &QComboBox::currentIndexChanged, cost, fillCost);
        fillCost();
    }
    return true;
}

template<class Position>
void addPositionList(QFormLayout& form, const QString& title, QListWidget& list,
                     std::vector<Position>& positions) {
    auto* row = new QHBoxLayout;
    row->setSpacing(7);
    auto* remove = new QPushButton("Удалить");
    remove->setAccessibleName(title == "Работы" ? "Удалить работу" : "Удалить расходник");
    list.setAccessibleName(title);
    remove->setAutoDefault(false);
    remove->setEnabled(false);
    list.setFixedHeight(form.parentWidget()->screen()->availableGeometry().height() < 540 ? 41 : 59);
    row->addWidget(&list, 1);
    row->addWidget(remove);
    form.addRow(title, row);
    QObject::connect(&list, &QListWidget::currentRowChanged, remove, [remove](int index) {
        remove->setEnabled(index >= 0);
    });
    QObject::connect(remove, &QPushButton::clicked, &list, [&list, &positions] {
        const int row = list.currentRow();
        if (row < 0) return;
        positions.erase(positions.begin() + row);
        delete list.takeItem(row);
    });
}
}

void GarageWindow::ownerDialog(bool editing) {
    if (editing && owners.currentIndex() < 0) return;
    int id = editing ? owners.currentData().toInt() : 0;
    const int selectedCar = editing ? cars.currentData().toInt() : 0;
    QDialog dialog(this);
    dialog.setWindowTitle(editing ? "Изменить владельца" : "Новый владелец");
    QFormLayout form(&dialog);
    setupForm(form, 465);
    QLineEdit name, address, phone;
    name.setPlaceholderText("Имя или ФИО");
    address.setPlaceholderText("Необязательно");
    phone.setPlaceholderText("Необязательно");
    if (editing) {
        try {
            const auto owner = db.findOwnerById(id);
            if (!owner) {
                QMessageBox::warning(this, "Владелец", "Владелец не найден");
                return;
            }
            name.setText(QString::fromStdString(owner->getOwnerName()));
            address.setText(QString::fromStdString(owner->getOwnerAddress()));
            phone.setText(QString::fromStdString(owner->getOwnerPhone()));
        } catch (const std::exception& e) {
            QMessageBox::warning(this, "Не удалось открыть карточку", QString::fromUtf8(e.what()));
            return;
        }
    }
    form.addRow("Имя", &name);
    form.addRow("Адрес", &address);
    form.addRow("Телефон", &phone);
    QPushButton save("Сохранить");
    addFormActions(form, save);
    auto validate = [&] { save.setEnabled(!name.text().trimmed().isEmpty()); };
    connect(&name, &QLineEdit::textChanged, &dialog, validate);
    validate();

    connect(&save, &QPushButton::clicked, &dialog, [&] {
        try {
            const Owner owner(id, name.text().trimmed().toStdString(),
                              address.text().trimmed().toStdString(), phone.text().trimmed().toStdString());
            if (editing) db.updateOwner(owner);
            else id = db.addOwner(owner);
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        reloadOwners(id, selectedCar);
        if (!editing) sections.setCurrentIndex(0);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Не удалось обновить список владельцев", QString::fromUtf8(e.what()));
    }
}

void GarageWindow::carDialog(bool editing) {
    const Car* car = editing ? currentCar() : nullptr;
    if (owners.currentIndex() < 0 || (editing && !car)) return;
    int id = editing ? car->getId() : 0;
    const int oldOwnerId = owners.currentData().toInt();
    QDialog dialog(this);
    dialog.setWindowTitle(editing ? "Изменить автомобиль" : "Новая машина — " + owners.currentText());
    QFormLayout form(&dialog);
    setupForm(form, 465);
    QLineEdit plate, brand, modelField;
    QSpinBox year, mileage, price;
    year.setRange(1, 9999);
    year.setValue(QDate::currentDate().year());
    mileage.setRange(0, std::numeric_limits<int>::max());
    price.setRange(0, std::numeric_limits<int>::max());
    if (car) {
        plate.setText(QString::fromStdString(car->getPlateNumber()));
        brand.setText(QString::fromStdString(car->getBrand()));
        modelField.setText(QString::fromStdString(car->getModel()));
        year.setValue(car->getYear());
        mileage.setValue(car->getMileage());
        price.setValue(car->getPrice());
    }
    form.addRow("Госномер", &plate);
    form.addRow("Марка", &brand);
    form.addRow("Модель", &modelField);
    form.addRow("Год выпуска", &year);
    form.addRow("Пробег, км", &mileage);
    form.addRow("Цена", &price);

    GarageComboBox owner;
    owner.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    if (editing) {
        for (int i = 0; i < owners.count(); ++i) {
            const QString text = owners.itemText(i) + "  ·  № " + owners.itemData(i).toString();
            owner.addItem(text, owners.itemData(i));
            owner.setItemData(i, owners.itemData(i, Qt::ToolTipRole), Qt::ToolTipRole);
        }
        owner.setCurrentIndex(owners.currentIndex());
        form.addRow("Владелец", &owner);
    }
    QLabel hint;
    hint.setObjectName("formHint");
    hint.setWordWrap(true);
    form.addRow(&hint);
    QPushButton save("Сохранить");
    addFormActions(form, save);
    auto validate = [&] {
        const bool missing = plate.text().trimmed().isEmpty() || brand.text().trimmed().isEmpty()
                             || modelField.text().trimmed().isEmpty();
        const bool lower = car && mileage.value() < car->getMileage();
        save.setEnabled(!missing && !lower);
        if (lower) hint.setText(QString("Пробег нельзя уменьшить. Сейчас на одометре %1 км.").arg(car->getMileage()));
        else if (missing) hint.setText("Укажите госномер, марку и модель.");
        else if (editing && owner.currentData().toInt() != oldOwnerId)
            hint.setText("История и планы останутся у машины. В закрытых нарядах сохранится имя заказчика.");
        else hint.clear();
        hint.setVisible(!hint.text().isEmpty());
    };
    for (auto* field : {&plate, &brand, &modelField})
        connect(field, &QLineEdit::textChanged, &dialog, validate);
    connect(&mileage, &QSpinBox::valueChanged, &dialog, validate);
    connect(&owner, &QComboBox::currentIndexChanged, &dialog, validate);
    validate();

    int ownerId = oldOwnerId;
    connect(&save, &QPushButton::clicked, &dialog, [&] {
        try {
            if (editing) ownerId = owner.currentData().toInt();
            const Car updated(id, ownerId, plate.text().trimmed().toStdString(),
                              brand.text().trimmed().toStdString(), modelField.text().trimmed().toStdString(),
                              year.value(), mileage.value(), price.value());
            if (editing) db.updateCar(updated);
            else id = db.addCar(updated);
            dialog.accept();
        } catch (const std::exception& e) { showError(dialog, e); }
    });
    if (dialog.exec() != QDialog::Accepted) return;
    {
        const QSignalBlocker block(owners);
        owners.setCurrentIndex(owners.findData(ownerId));
    }
    reloadCars(id);
    if (!editing) sections.setCurrentIndex(0);
}

void GarageWindow::updateMileage() {
    const auto* car = currentCar();
    if (!car) return;
    const int id = car->getId();
    QDialog dialog(this);
    dialog.setWindowTitle("Обновить пробег");
    QFormLayout form(&dialog);
    setupForm(form, 390);
    QLineEdit mileage(QString::number(car->getMileage()));
    mileage.selectAll();
    QPushButton save("Сохранить");
    form.addRow("Пробег, км", &mileage);
    QLabel hint;
    hint.setObjectName("formHint");
    form.addRow(&hint);
    addFormActions(form, save);
    int value = car->getMileage();
    connect(&mileage, &QLineEdit::textChanged, &dialog, [&](const QString& text) {
        bool valid = false;
        value = text.simplified().remove(' ').toInt(&valid);
        save.setEnabled(valid && value >= car->getMileage());
        if (!valid || value < 0) hint.setText("Введите целое число от нуля.");
        else if (value < car->getMileage()) hint.setText("Пробег нельзя уменьшить.");
        else hint.clear();
    });
    connect(&save, &QPushButton::clicked, &dialog, [&] {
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
    setupForm(form, 505);
    GarageComboBox work;
    if (!addCatalogRow(form, db, CatalogKind::Work, work)) return;
    QSpinBox dueMileage, kmInterval, daysInterval;
    dueMileage.setRange(0, std::numeric_limits<int>::max());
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
        dueMileage.setValue(car->getMileage());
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
    form.addRow("Пробег следующего ТО, км", &dueMileage);
    form.addRow("Дата следующего ТО", &dueDate);
    form.addRow("Интервал, км", &kmInterval);
    form.addRow("Интервал, дней", &daysInterval);
    QPushButton save("Сохранить план");
    addFormActions(form, save);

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
    setupForm(form, 540);
    form.setVerticalSpacing(dialog.screen()->availableGeometry().height() < 540 ? 2 : 5);
    QDateEdit date(QDate::currentDate());
    setupDate(date);
    QSpinBox mileage, workCost, materialCost;
    mileage.setRange(0, std::numeric_limits<int>::max());
    mileage.setValue(car->getMileage());
    mileage.setSuffix(" км");
    GarageComboBox work, material;
    QPushButton addWork("Добавить работу"), addMaterial("Добавить материал"), save("Сохранить наряд");
    addWork.setAutoDefault(false);
    addMaterial.setAutoDefault(false);
    QListWidget workList, materialList;
    std::vector<Work> works;
    std::vector<Material> materials;
    form.addRow("Дата визита", &date);
    form.addRow("Пробег", &mileage);
    if (!addCatalogRow(form, db, CatalogKind::Work, work, &workCost)) return;
    form.addRow("Стоимость работы", &workCost);
    form.addRow(&addWork);
    addPositionList(form, "Работы", workList, works);
    if (!addCatalogRow(form, db, CatalogKind::Material, material, &materialCost)) return;
    form.addRow("Стоимость расходника", &materialCost);
    form.addRow(&addMaterial);
    addPositionList(form, "Материалы", materialList, materials);
    QLabel total;
    total.setObjectName("orderTotal");
    addFormActions(form, save, &total);
    auto updateTotal = [&] {
        qint64 sum = 0;
        for (const auto& entry : works) sum += entry.getCost();
        for (const auto& entry : materials) sum += entry.getCost();
        total.setText("Итого  " + QLocale(QLocale::Russian, QLocale::Russia).toString(sum));
        save.setEnabled(!works.empty());
        save.setToolTip(works.empty() ? "Сначала добавьте работу" : "");
    };
    for (auto* list : {&workList, &materialList}) {
        connect(list->model(), &QAbstractItemModel::rowsInserted, &total, updateTotal);
        connect(list->model(), &QAbstractItemModel::rowsRemoved, &total, updateTotal);
        list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        list->setTextElideMode(Qt::ElideMiddle);
    }
    updateTotal();
    connect(&addWork, &QPushButton::clicked, &dialog, [&] {
        works.emplace_back(work.currentData().toInt(), work.currentText().toStdString(), workCost.value());
        workList.addItem(QString("%1 — %2").arg(work.currentText()).arg(workCost.value()));
        workList.setCurrentRow(workList.count() - 1);
        workList.currentItem()->setToolTip(workList.currentItem()->text());
    });
    connect(&addMaterial, &QPushButton::clicked, &dialog, [&] {
        materials.emplace_back(material.currentData().toInt(), material.currentText().toStdString(), materialCost.value());
        materialList.addItem(QString("%1 — %2").arg(material.currentText()).arg(materialCost.value()));
        materialList.setCurrentRow(materialList.count() - 1);
        materialList.currentItem()->setToolTip(materialList.currentItem()->text());
    });
    connect(&save, &QPushButton::clicked, &dialog, [&] {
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
