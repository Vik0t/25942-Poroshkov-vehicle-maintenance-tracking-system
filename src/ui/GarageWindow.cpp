#include "GarageWindow.hpp"
#include "GarageArtwork.hpp"

#include <QDate>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLineEdit>
#include <QLinearGradient>
#include <QLocale>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScreen>
#include <QSignalBlocker>
#include <QStylePainter>
#include <QTabBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtWidgets/qdrawutil.h>
#include <algorithm>
#include <format>

void GarageComboBox::paintEvent(QPaintEvent* event) {
    QStyleOptionComboBox option;
    initStyleOption(&option);
    if (option.currentText.isEmpty()) {
        QComboBox::paintEvent(event);
        return;
    }
    const auto textRect = style()->subControlRect(QStyle::CC_ComboBox, &option,
                                                   QStyle::SC_ComboBoxEditField, this);
    const int available = textRect.width() - 6;
    const int split = option.currentText.lastIndexOf(" · ");
    if (objectName() == "cars" && split > 0) {
        const auto plate = option.currentText.mid(split);
        const int room = available - fontMetrics().horizontalAdvance(plate);
        option.currentText = room > 24
            ? fontMetrics().elidedText(option.currentText.left(split), Qt::ElideRight, room) + plate
            : fontMetrics().elidedText(plate.mid(3), Qt::ElideRight, available);
    } else {
        option.currentText = fontMetrics().elidedText(option.currentText, Qt::ElideRight, available);
    }
    QStylePainter painter(this);
    painter.drawComplexControl(QStyle::CC_ComboBox, option);
    painter.drawControl(QStyle::CE_ComboBoxLabel, option);
}

void GarageComboBox::showPopup() {
    const int limit = screen()->availableGeometry().width() - 48;
    view()->setMinimumWidth(std::min(view()->sizeHintForColumn(0) + 32, limit));
    QComboBox::showPopup();
}

namespace {
QString distanceText(qint64 km) {
    static const QLocale russian(QLocale::Russian, QLocale::Russia);
    return russian.toString(km) + " км";
}

QString dayText(std::chrono::sys_days date) {
    return QString::fromStdString(std::format("{:%d.%m.%Y}", date));
}

std::chrono::sys_days currentDay() {
    const QDate now = QDate::currentDate();
    return std::chrono::sys_days{std::chrono::year{now.year()} / now.month() / now.day()};
}

QLabel* label(const QString& text, const QString& name) {
    auto* result = new QLabel;
    result->setObjectName(name);
    result->setTextFormat(Qt::PlainText);
    result->setText(text);
    result->setWordWrap(true);
    return result;
}

void detailRow(QVBoxLayout* layout, const QString& title, const QString& value) {
    auto* row = new QHBoxLayout;
    row->addWidget(label(title, "detailKey"), 1);
    row->addWidget(label(value, "detailValue"), 0, Qt::AlignRight);
    layout->addLayout(row);
}

QVBoxLayout* card(QVBoxLayout* page) {
    auto* frame = new QFrame;
    frame->setObjectName("serviceCard");
    auto* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(5);
    page->addWidget(frame);
    return layout;
}

enum Priority { Due, Soon, Later };

Priority priority(const MaintenancePlan& plan, int mileage, std::chrono::sys_days today) {
    if (plan.isDue(mileage, today)) return Due;
    if (plan.getDueMileage() - mileage <= 500 || plan.getDueDate() <= today + std::chrono::days{14})
        return Soon;
    return Later;
}

void showPlans(QVBoxLayout* page, const std::vector<MaintenancePlan>& plans, int mileage) {
    const auto today = currentDay();
    if (plans.empty()) {
        page->addWidget(label("Плановых ТО пока нет", "sectionTitle"));
        page->addWidget(label("Задайте работу, пробег и дату следующего обслуживания.", "detailKey"));
    }
    for (const auto& plan : plans) {
        auto* layout = card(page);
        const auto state = priority(plan, mileage, today);
        QString status = state == Soon ? "По плану · скоро ТО" : "По плану";
        if (state == Due) {
            if (today < plan.getDueDate()) status = "Срок ТО наступил по пробегу";
            else if (mileage < plan.getDueMileage()) status = "Срок ТО наступил по дате";
            else status = "Срок ТО наступил по дате и пробегу";
        }
        layout->addWidget(label(status, state == Due ? "due" : "onTime"));
        layout->addWidget(label(QString::fromStdString(plan.getServiceType()), "sectionTitle"));

        const qint64 left = qint64(plan.getDueMileage()) - mileage;
        if (left == 0) {
            layout->addWidget(label("Порог пробега достигнут", "threshold"));
        } else {
            auto* readout = new QFrame;
            readout->setObjectName("distanceDisplay");
            auto* digits = new QVBoxLayout(readout);
            digits->setContentsMargins(11, 4, 11, 5);
            digits->setSpacing(1);
            digits->addWidget(label(left > 0 ? "Осталось по пробегу" : "Превышение пробега", "eyebrow"));
            digits->addWidget(label(distanceText(left > 0 ? left : -left), "remaining"));
            layout->addWidget(readout);
        }
        detailRow(layout, "При пробеге", distanceText(plan.getDueMileage()));
        detailRow(layout, "Или по дате", dayText(plan.getDueDate()));
    }
}

void showHistory(QVBoxLayout* page, const std::vector<ServiceOrder>& history) {
    if (history.empty()) {
        page->addWidget(label("Закрытых нарядов пока нет", "sectionTitle"));
    }
    for (auto it = history.rbegin(); it != history.rend(); ++it) {
        const auto& order = *it;
        auto* layout = card(page);
        layout->addWidget(label(QString("Наряд № %1").arg(order.getOrderId()), "sectionTitle"));
        layout->addWidget(label(dayText(order.getVisitedDate()) + "  ·  " +
                                distanceText(order.getMileageAtVisit()), "visitMeta"));
        layout->addWidget(label(QString::fromStdString(order.getServiceType()), "detailKey"));
        qint64 total = 0;
        layout->addWidget(label("Работы", "eyebrow"));
        for (const auto& work : order.getWorks()) {
            detailRow(layout, QString::fromStdString(work.getDescription()), QString::number(work.getCost()));
            total += work.getCost();
        }
        if (!order.getMaterials().empty()) {
            layout->addWidget(label("Расходники", "eyebrow"));
            for (const auto& material : order.getMaterials()) {
                detailRow(layout, QString::fromStdString(material.getName()), QString::number(material.getCost()));
                total += material.getCost();
            }
        }
        detailRow(layout, "Итого", QString::number(total));
    }
}

QVBoxLayout* replacePage(QScrollArea& scroll) {
    auto* page = new QWidget;
    page->setObjectName("scrollPage");
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 3, 4, 3);
    layout->setSpacing(9);
    layout->setSizeConstraint(QLayout::SetMinAndMaxSize);
    scroll.setWidget(page);
    return layout;
}

void setupSelector(QHBoxLayout* header, const QString& title, QComboBox& combo,
                   QPushButton& add, QPushButton& edit) {
    auto* block = new QVBoxLayout;
    block->setSpacing(1);
    auto* heading = new QHBoxLayout;
    heading->setSpacing(6);
    auto* caption = label(title, "headerCaption");
    caption->setWordWrap(false);
    caption->setBuddy(&combo);
    edit.setObjectName("editLink");
    edit.setCursor(Qt::PointingHandCursor);
    edit.setToolTip(edit.accessibleName());
    heading->addWidget(caption);
    heading->addWidget(&edit);
    heading->addStretch();
    block->addLayout(heading);
    auto* controls = new QHBoxLayout;
    controls->setSpacing(4);
    combo.setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    combo.setMinimumContentsLength(10);
    combo.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    controls->addWidget(&combo);
    add.setFixedWidth(32);
    controls->addWidget(&add);
    block->addLayout(controls);
    header->addLayout(block);
}
}

GarageWindow::GarageWindow(Database& database) : db(database) {
    setWindowTitle("Журнал СТО - обслуживание автомобилей");
    setMinimumSize(680, 440);
    const QSize available = screen()->availableGeometry().size();
    resize(QSize(1280, 720).boundedTo(available * 0.94));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* bar = new QFrame;
    bar->setObjectName("header");
    auto* top = new QHBoxLayout(bar);
    top->setContentsMargins(16, 7, 16, 10);
    top->setSpacing(11);
    auto* identity = new QHBoxLayout;
    identity->setSpacing(6);
    auto* wheel = new QLabel;
    wheel->setFixedSize(40, 40);
    wheel->setPixmap(windowIcon().pixmap(160, 160));
    wheel->setScaledContents(true);
    identity->addWidget(wheel);
    brand.setObjectName("brand");
    identity->addWidget(&brand);
    top->addLayout(identity);
    top->addStretch(1);
    auto* allPlans = new QPushButton("Все планы");
    top->addWidget(allPlans, 0, Qt::AlignBottom);
    connect(allPlans, &QPushButton::clicked, this, &GarageWindow::showSchedule);
    owners.setObjectName("owners");
    cars.setObjectName("cars");
    owners.setAccessibleName("Владелец");
    cars.setAccessibleName("Автомобиль");
    owners.setPlaceholderText("Нет владельцев");
    cars.setPlaceholderText("Нет машин");
    addOwnerButton.setToolTip("Добавить владельца");
    addOwnerButton.setAccessibleName(addOwnerButton.toolTip());
    addCarButton.setToolTip("Добавить машину");
    addCarButton.setAccessibleName(addCarButton.toolTip());
    editOwnerButton.setAccessibleName("Изменить владельца");
    editCarButton.setAccessibleName("Изменить автомобиль");
    setupSelector(top, "Владелец", owners, addOwnerButton, editOwnerButton);
    setupSelector(top, "Автомобиль", cars, addCarButton, editCarButton);
    root->addWidget(bar);

    auto* middle = new QHBoxLayout;
    middle->setContentsMargins(22, 12, 22, 12);
    auto* pictureColumn = new QVBoxLayout;
    pictureColumn->addStretch();
    vehicleCaption.setObjectName("vehicleCaption");
    pictureColumn->addWidget(&vehicleCaption, 0, Qt::AlignLeft);
    middle->addLayout(pictureColumn, 1);
    auto* planTab = new QWidget;
    planTab->setObjectName("planTab");
    auto* planLayout = new QVBoxLayout(planTab);
    planLayout->setContentsMargins(8, 6, 8, 8);
    planLayout->setSpacing(5);
    for (auto* page : {&plansPage, &historyPage}) {
        page->setWidgetResizable(true);
        page->setFrameShape(QFrame::NoFrame);
        page->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
    planLayout->addWidget(&plansPage, 1);
    lastVisitButton.setObjectName("lastVisit");
    planLayout->addWidget(&lastVisitButton);
    planLayout->addWidget(&planButton);
    planLayout->addWidget(&firstEntryButton);
    sections.setObjectName("sections");
    sections.addTab(planTab, "План ТО");
    sections.addTab(&historyPage, "История");
    sections.setDocumentMode(true);
    sections.tabBar()->setExpanding(true);
    sections.setAccessibleName("Обслуживание автомобиля");
    middle->addWidget(&sections, 0, Qt::AlignVCenter);
    root->addLayout(middle, 1);

    auto* footer = new QFrame;
    footer->setObjectName("footer");
    auto* bottom = new QHBoxLayout(footer);
    bottom->setContentsMargins(16, 10, 16, 10);
    bottom->setSpacing(10);
    bottom->addWidget(label("Одометр", "headerCaption"));
    odometer.setObjectName("odometer");
    bottom->addWidget(&odometer);
    bottom->addWidget(&mileageButton);
    bottom->addStretch();
    orderButton.setObjectName("primary");
    bottom->addWidget(&orderButton);
    root->addWidget(footer);

    connect(&owners, &QComboBox::currentIndexChanged, this, [this] { reloadCars(); });
    connect(&cars, &QComboBox::currentIndexChanged, this, [this] { refreshCard(); });
    connect(&lastVisitButton, &QPushButton::clicked, this, [this] { sections.setCurrentIndex(1); });
    connect(&addOwnerButton, &QPushButton::clicked, this, [this] { ownerDialog(false); });
    connect(&editOwnerButton, &QPushButton::clicked, this, [this] { ownerDialog(true); });
    connect(&addCarButton, &QPushButton::clicked, this, [this] { carDialog(false); });
    connect(&editCarButton, &QPushButton::clicked, this, [this] { carDialog(true); });
    connect(&firstEntryButton, &QPushButton::clicked, this, [this] {
        if (owners.count()) carDialog(false);
        else ownerDialog(false);
    });
    connect(&mileageButton, &QPushButton::clicked, this, &GarageWindow::updateMileage);
    connect(&planButton, &QPushButton::clicked, this, &GarageWindow::editPlan);
    connect(&orderButton, &QPushButton::clicked, this, &GarageWindow::createOrder);
    reloadOwners();
}

void GarageWindow::reloadOwners(int selectedId, int carId) {
    const auto list = db.findAllOwners();
    {
        const QSignalBlocker block(owners);
        owners.clear();
        for (const auto& owner : list) {
            const QString name = QString::fromStdString(owner.getOwnerName());
            QStringList details{name};
            if (!owner.getOwnerPhone().empty()) details << QString::fromStdString(owner.getOwnerPhone());
            if (!owner.getOwnerAddress().empty()) details << QString::fromStdString(owner.getOwnerAddress());
            owners.addItem(name, owner.getOwnerId());
            owners.setItemData(owners.count() - 1, details.join('\n'), Qt::ToolTipRole);
        }
        if (owners.count()) owners.setCurrentIndex(std::max(0, owners.findData(selectedId)));
    }
    reloadCars(carId);
}

const Car* GarageWindow::currentCar() const {
    const int row = cars.currentIndex();
    return row >= 0 && row < static_cast<int>(ownerCars.size()) ? &ownerCars[row] : nullptr;
}

void GarageWindow::reloadCars(int selectId) {
    owners.setToolTip(owners.currentData(Qt::ToolTipRole).toString());
    {
        const QSignalBlocker block(cars);
        cars.clear();
        ownerCars.clear();
        if (owners.currentIndex() >= 0) {
            try {
                ownerCars = db.findCarsByOwner(owners.currentData().toInt());
            } catch (const std::exception& e) {
                QMessageBox::warning(this, "Не удалось загрузить машины", QString::fromUtf8(e.what()));
            }
            for (const Car& car : ownerCars) {
                const QString title = QString::fromStdString(car.getBrand() + " " + car.getModel());
                cars.addItem(title + " · " + QString::fromStdString(car.getPlateNumber()), car.getId());
                cars.setItemData(cars.count() - 1, cars.itemText(cars.count() - 1), Qt::ToolTipRole);
            }
        }
        if (cars.count()) cars.setCurrentIndex(std::max(0, cars.findData(selectId)));
    }
    refreshCard();
}

void GarageWindow::refreshCard() {
    const Car* car = currentCar();
    cars.setToolTip(cars.currentText());
    addCarButton.setEnabled(owners.currentIndex() >= 0);
    editOwnerButton.setEnabled(owners.currentIndex() >= 0);
    editCarButton.setEnabled(car != nullptr);
    for (auto* button : {&orderButton, &mileageButton, &planButton}) button->setEnabled(car != nullptr);
    make = car ? QString::fromStdString(car->getBrand()).toUpper() : QString();
    model = car ? QString::fromStdString(car->getModel()).toUpper() : QStringLiteral("ГАРАЖ");
    const auto art = car ? artworkFor(make, model) : GarageArtwork{};
    if (vehicleResource != art.resource) {
        vehicleResource = art.resource;
        scene = emptyGarage;
        if (!art.resource.isEmpty()) {
            const QPixmap parkedCar(art.resource);
            QPainter painter(&scene);
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            painter.drawPixmap(scene.rect(), parkedCar);
        }
    }
    vehicleCaption.setText(art.caption);
    vehicleCaption.setVisible(!art.caption.isEmpty());
    odometer.setText(car ? distanceText(car->getMileage()) : "—");
    lastVisitButton.hide();
    auto* planLayout = replacePage(plansPage);
    auto* historyLayout = replacePage(historyPage);
    planButton.setVisible(car != nullptr);
    firstEntryButton.setVisible(car == nullptr);
    if (car) {
        try {
            const auto history = db.findServiceHistory(car->getId());
            showPlans(planLayout, db.findMaintenancePlansByCar(car->getId()), car->getMileage());
            showHistory(historyLayout, history);
            if (!history.empty()) {
                const auto& latest = history.back();
                lastVisitButton.setText(QString("Последний наряд № %1  ·  %2  ›")
                                        .arg(latest.getOrderId()).arg(dayText(latest.getVisitedDate())));
                lastVisitButton.show();
            }
        } catch (const std::exception& e) {
            planLayout->addWidget(label("Не удалось загрузить обслуживание", "sectionTitle"));
            historyLayout->addWidget(label(QString::fromUtf8(e.what()), "detailKey"));
        }
    } else {
        const QString message = owners.count() ? "У владельца пока нет машин" : "Добавьте первого владельца";
        planLayout->addWidget(label(message, "sectionTitle"));
        firstEntryButton.setText(owners.count() ? "Добавить машину" : "Добавить владельца");
        historyLayout->addWidget(label(message, "sectionTitle"));
    }
    planLayout->addStretch();
    historyLayout->addStretch();
    update();
}

void GarageWindow::showSchedule() {
    std::vector<ScheduledService> entries;
    try {
        entries = db.findAllServices();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Не удалось загрузить планы", QString::fromUtf8(e.what()));
        return;
    }
    if (entries.empty()) {
        QMessageBox::information(this, "Все планы", "Выберите автомобиль и задайте первый план ТО.");
        return;
    }

    const auto today = currentDay();
    auto urgency = [today](const ScheduledService& entry) {
        return priority(entry.plan, entry.mileage, today);
    };
    std::stable_sort(entries.begin(), entries.end(), [&](const auto& a, const auto& b) {
        return urgency(a) < urgency(b);
    });

    QDialog dialog(this);
    dialog.setWindowTitle("Все планы ТО");
    dialog.setMinimumWidth(650);
    dialog.resize(QSize(1010, 435).boundedTo(screen()->availableGeometry().size() * 0.94));
    QVBoxLayout layout(&dialog);
    layout.setContentsMargins(18, 16, 18, 16);
    layout.setSpacing(12);
    QLineEdit search;
    search.setPlaceholderText("Поиск по номеру, машине, владельцу или работе");
    search.setClearButtonEnabled(true);
    layout.addWidget(&search);

    QTableWidget table(static_cast<int>(entries.size()), 6);
    table.setHorizontalHeaderLabels({"Статус", "Автомобиль", "Владелец", "Работа", "Пробег ТО", "Дата ТО"});
    table.setEditTriggers(QAbstractItemView::NoEditTriggers);
    table.setSelectionBehavior(QAbstractItemView::SelectRows);
    table.setSelectionMode(QAbstractItemView::SingleSelection);
    table.setWordWrap(true);
    table.verticalHeader()->hide();
    table.verticalHeader()->setMinimumSectionSize(56);
    table.verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table.horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table.horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table.horizontalHeader()->setMinimumSectionSize(78);
    table.horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table.horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table.horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    table.setAlternatingRowColors(true);
    table.setShowGrid(false);
    for (int row = 0; row < table.rowCount(); ++row) {
        const auto& entry = entries[row];
        const auto state = urgency(entry);
        auto* status = new QTableWidgetItem("По плану");
        if (state == Due) {
            status->setText("Пора на ТО");
            status->setForeground(QColor("#ffb392"));
        } else if (state == Soon) {
            status->setText("Скоро");
            status->setForeground(QColor("#e2f1a0"));
        }
        table.setItem(row, 0, status);
        QString carLabel = QString::fromStdString(entry.car);
        carLabel.replace(" · ", "\n");
        const QStringList values{carLabel, QString::fromStdString(entry.ownerName),
                                 QString::fromStdString(entry.plan.getServiceType()),
                                 distanceText(entry.plan.getDueMileage()), dayText(entry.plan.getDueDate())};
        for (int col = 0; col < values.size(); ++col) {
            auto* cell = new QTableWidgetItem(values[col]);
            cell->setToolTip(values[col]);
            table.setItem(row, col + 1, cell);
        }
    }
    layout.addWidget(&table);
    auto* actions = new QHBoxLayout;
    const QString legend = "Скоро — осталось до 500 км или 14 дней";
    auto* hint = label(legend, "detailKey");
    actions->addWidget(hint, 1);
    QPushButton open("Открыть карточку");
    open.setObjectName("primary");
    open.setDefault(true);
    actions->addWidget(&open);
    layout.addLayout(actions);
    table.selectRow(0);
    connect(&search, &QLineEdit::textChanged, &dialog, [&](const QString& text) {
        int first = -1;
        const auto filter = text.trimmed();
        for (int row = 0; row < table.rowCount(); ++row) {
            const bool matches = table.item(row, 1)->text().simplified().contains(filter, Qt::CaseInsensitive)
                || table.item(row, 2)->text().contains(filter, Qt::CaseInsensitive)
                || table.item(row, 3)->text().contains(filter, Qt::CaseInsensitive);
            table.setRowHidden(row, !matches);
            if (matches && first < 0) first = row;
        }
        open.setEnabled(first >= 0);
        hint->setText(first < 0 ? "Совпадений нет" : legend);
        if (first >= 0) table.selectRow(first);
    });
    connect(&open, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(&table, &QTableWidget::cellDoubleClicked, &dialog, &QDialog::accept);
    if (dialog.exec() != QDialog::Accepted || table.currentRow() < 0) return;

    const auto& selected = entries[table.currentRow()];
    {
        const QSignalBlocker block(owners);
        owners.setCurrentIndex(owners.findData(selected.ownerId));
    }
    reloadCars(selected.plan.getCarId());
    sections.setCurrentIndex(0);
}

void GarageWindow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    brand.setText(width() < 840 ? "СТО" : "ЖУРНАЛ СТО");
    owners.setFixedWidth(std::clamp(width()/5, 144, 272));
    cars.setFixedWidth(std::clamp(width()/4, 195, 340));
    sections.setFixedWidth(std::clamp(width() / 3, 305, 465));
    sections.setFixedHeight(std::clamp(height() - 155, 245, 401));
}

void GarageWindow::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor("#19161d"));
    if (!scene.isNull()) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // Keep the parking space in proportion. Only the upper wall and the
        // right edge extend when the service panel leaves less room for the car.
        const qreal scale = std::min({qreal(width()) / scene.width(),
                                      (width() - sections.width() - 30) / (0.69 * scene.width()),
                                      (height() - 70) / (0.76 * scene.height())});
        const int upperWall = qRound(scene.height() * 0.25);
        const int parkingWidth = qRound(scene.width() * 0.75);
        const int bottom = height() - std::clamp(qRound(78 - 0.16 * scene.height() * scale), 0, 48);
        const QMargins source(0, upperWall, scene.width() - parkingWidth, 0);
        const QMargins target(0, bottom - qRound((scene.height() - upperWall) * scale),
                              width() - qRound(parkingWidth * scale), 0);
        qDrawBorderPixmap(&painter, QRect(0, 0, width(), bottom), target, scene, scene.rect(), source);
    }
    QLinearGradient shade(0, 0, 0, height());
    shade.setColorAt(0, QColor(12, 9, 19, 100));
    shade.setColorAt(0.4, Qt::transparent);
    shade.setColorAt(1, QColor(13, 10, 18, 60));
    painter.fillRect(rect(), shade);

    const int available = std::max(110, width() - sections.width() - 90);
    QFont face("Impact");
    face.setStyleHint(QFont::SansSerif);
    face.setBold(true);
    face.setPixelSize(std::clamp(width() / 12, 52, 112));
    while (face.pixelSize() > 30 && QFontMetrics(face).horizontalAdvance(model) > available)
        face.setPixelSize(face.pixelSize() - 2);
    const QString name = QFontMetrics(face).elidedText(model, Qt::ElideRight, available);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(29, 106);
    QFont small("Exo 2");
    small.setItalic(true);
    small.setBold(true);
    small.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    small.setPixelSize(17);
    painter.setFont(small);
    painter.setPen(QColor("#ecede8"));
    painter.drawText(4, 0, QFontMetrics(small).elidedText(make, Qt::ElideRight, available));
    painter.translate(0, QFontMetrics(face).capHeight() + 6);
    painter.shear(-0.14, 0);
    QPainterPath letters;
    letters.addText(0, 0, face, name);
    painter.fillPath(letters.translated(2.5, 3), QColor("#403047"));
    QLinearGradient chrome(0, -QFontMetrics(face).capHeight(), 0, 0);
    chrome.setColorAt(0, QColor("#ffffff"));
    chrome.setColorAt(0.46, QColor("#d7d8df"));
    chrome.setColorAt(0.49, QColor("#777786"));
    chrome.setColorAt(1, QColor("#f6f4ec"));
    painter.setPen(QPen(QColor("#e2dfdf"), 0.9));
    painter.setBrush(chrome);
    painter.drawPath(letters);
}
