#include "GarageWindow.hpp"
#include "GarageArtwork.hpp"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLinearGradient>
#include <QLocale>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScreen>
#include <QSignalBlocker>
#include <QTabBar>
#include <QVBoxLayout>
#include <QtWidgets/qdrawutil.h>
#include <algorithm>
#include <format>

namespace {
QString distanceText(qint64 km) {
    static const QLocale russian(QLocale::Russian, QLocale::Russia);
    return russian.toString(km) + " км";
}

QString dayText(std::chrono::sys_days date) {
    return QString::fromStdString(std::format("{:%d.%m.%Y}", date));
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
    layout->setContentsMargins(15, 14, 15, 14);
    layout->setSpacing(7);
    page->addWidget(frame);
    return layout;
}

void showPlans(QVBoxLayout* page, const std::vector<MaintenancePlan>& plans, int mileage) {
    const QDate now = QDate::currentDate();
    const std::chrono::sys_days today{std::chrono::year{now.year()} / now.month() / now.day()};
    if (plans.empty()) {
        page->addWidget(label("Плановых ТО пока нет", "sectionTitle"));
        page->addWidget(label("Задайте работу, пробег и дату следующего обслуживания.", "detailKey"));
    }
    for (const auto& plan : plans) {
        auto* layout = card(page);
        const bool due = plan.isDue(mileage, today);
        QString status = "По плану";
        if (due) status = today >= plan.getDueDate() ? "Срок ТО наступил по дате" : "Срок ТО наступил по пробегу";
        layout->addWidget(label(status, due ? "due" : "onTime"));
        layout->addWidget(label(QString::fromStdString(plan.getServiceType()), "sectionTitle"));

        const qint64 left = qint64(plan.getDueMileage()) - mileage;
        if (left == 0) {
            layout->addWidget(label("Порог пробега достигнут", "threshold"));
        } else {
            auto* readout = new QFrame;
            readout->setObjectName("distanceDisplay");
            auto* digits = new QVBoxLayout(readout);
            digits->setContentsMargins(11, 7, 11, 8);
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
            detailRow(layout, QString::fromStdString(work.workDescription), QString::number(work.workCost));
            total += work.workCost;
        }
        if (!order.getMaterials().empty()) {
            layout->addWidget(label("Расходники", "eyebrow"));
            for (const auto& material : order.getMaterials()) {
                detailRow(layout, QString::fromStdString(material.materialName), QString::number(material.materialCost));
                total += material.materialCost;
            }
        }
        detailRow(layout, "Итого", QString::number(total));
    }
}

QVBoxLayout* replacePage(QScrollArea& scroll) {
    auto* page = new QWidget;
    page->setObjectName("scrollPage");
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(4, 5, 4, 5);
    layout->setSpacing(9);
    layout->setSizeConstraint(QLayout::SetMinAndMaxSize);
    scroll.setWidget(page);
    return layout;
}

void setupSelector(QHBoxLayout* header, const QString& title, QComboBox& combo, QPushButton& add) {
    auto* block = new QVBoxLayout;
    block->setSpacing(3);
    auto* caption = label(title, "headerCaption");
    caption->setBuddy(&combo);
    block->addWidget(caption);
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
    setWindowTitle("Журнал СТО — обслуживание автомобилей");
    setMinimumSize(680, 440);
    const QSize available = screen()->availableGeometry().size();
    resize(QSize(1280, 720).boundedTo(available * 0.94));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* bar = new QFrame;
    bar->setObjectName("header");
    auto* top = new QHBoxLayout(bar);
    top->setContentsMargins(23, 10, 23, 12);
    top->setSpacing(14);
    auto* brand = new QLabel("<span style='color:#d5eb92'>///</span> ЖУРНАЛ СТО");
    brand->setObjectName("brand");
    top->addWidget(brand);
    top->addStretch(1);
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
    setupSelector(top, "Владелец", owners, addOwnerButton);
    setupSelector(top, "Автомобиль", cars, addCarButton);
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
    planLayout->setContentsMargins(9, 9, 9, 9);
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
    bottom->setContentsMargins(23, 10, 23, 10);
    bottom->setSpacing(12);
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
    connect(&addOwnerButton, &QPushButton::clicked, this, &GarageWindow::addOwner);
    connect(&addCarButton, &QPushButton::clicked, this, &GarageWindow::addCar);
    connect(&firstEntryButton, &QPushButton::clicked, this, [this] {
        if (owners.count()) addCar();
        else addOwner();
    });
    connect(&mileageButton, &QPushButton::clicked, this, &GarageWindow::updateMileage);
    connect(&planButton, &QPushButton::clicked, this, &GarageWindow::editPlan);
    connect(&orderButton, &QPushButton::clicked, this, &GarageWindow::createOrder);
    {
        const QSignalBlocker block(owners);
        for (const auto& owner : db.findAllOwners()) {
            owners.addItem(QString::fromStdString(owner.getOwnerName()), owner.getOwnerId());
        }
        if (owners.count()) owners.setCurrentIndex(0);
    }
    reloadCars();
}

const Car* GarageWindow::currentCar() const {
    const int row = cars.currentIndex();
    return row >= 0 && row < static_cast<int>(ownerCars.size()) ? &ownerCars[row] : nullptr;
}

void GarageWindow::reloadCars(int selectId) {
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
                const QString title = QString::fromStdString(car.vehicleBrand + " " + car.model);
                cars.addItem(title + " · " + QString::fromStdString(car.plateNumber), car.getId());
            }
        }
        if (cars.count()) cars.setCurrentIndex(std::max(0, cars.findData(selectId)));
    }
    refreshCard();
}

void GarageWindow::refreshCard() {
    const Car* car = currentCar();
    addCarButton.setEnabled(owners.currentIndex() >= 0);
    for (auto* button : {&orderButton, &mileageButton, &planButton}) button->setEnabled(car != nullptr);
    make = car ? QString::fromStdString(car->vehicleBrand).toUpper() : QString();
    model = car ? QString::fromStdString(car->model).toUpper() : QStringLiteral("ГАРАЖ");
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
    odometer.setText(car ? distanceText(car->mileage) : "—");
    lastVisitButton.hide();
    auto* planLayout = replacePage(plansPage);
    auto* historyLayout = replacePage(historyPage);
    planButton.setVisible(car != nullptr);
    firstEntryButton.setVisible(car == nullptr);
    if (car) {
        try {
            const auto history = db.findServiceHistory(car->getId());
            showPlans(planLayout, db.findMaintenancePlansByCar(car->getId()), car->mileage);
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

void GarageWindow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    owners.setFixedWidth(std::clamp(width()/7, 108, 195));
    cars.setFixedWidth(std::clamp(width()/5, 154, 256));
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
