#ifndef GUI_MAIN_WINDOW_H
#define GUI_MAIN_WINDOW_H

#include "gui_utils.h"
#include "map_widget.h"
#include "management_dialog.h"
#include "BLL/route_manager.h"

#include <QComboBox>
#include <QElapsedTimer>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace gui {
class MainWindow final : public QMainWindow {
    public:
        explicit MainWindow(RouteManager& routeManager);

    private:
        void buildUi();

        QWidget* createControlPanel(QWidget* parent);

        QComboBox* addSelector(QVBoxLayout* layout, const QString& label);

        void refreshIntersectionCombos();

        static int currentId(const QComboBox* combo);

        void syncSelections();

        void updateSelectionLabels();

        void selectIntersection(int id);

        void calculateRoute(RouteMode mode);

        void startSimulation();

        void updateAnimation();

        void resetRoute();

        void manageData();

        RouteManager& routeManager;
        const MapView& mapView;
        MapWidget* mapWidget = nullptr;
        QComboBox* taxiCombo = nullptr;
        QComboBox* pickupCombo = nullptr;
        QComboBox* destinationCombo = nullptr;
        QLabel* selectionLabel = nullptr;
        QLabel* statusLabel = nullptr;
        QLabel* metricsLabel = nullptr;
        QLabel* pathLabel = nullptr;
        QTimer animationTimer;
        QElapsedTimer taxiTimer;
        RouteResult routeResult;
        int taxiId = -1;
        int pickupId = -1;
        int destinationId = -1;
    };


MainWindow::MainWindow(RouteManager& routeManager)
    : routeManager(routeManager), mapView(routeManager.getMapView()) {
    setWindowTitle("PBL2 | Ban do va tim duong Dijkstra");
    resize(1360, 850);
    setMinimumSize(1000, 700);
    buildUi();

    const int count = static_cast<int>(mapView.intersectionCount);
    taxiId = mapView.intersections[0].id;
    pickupId = mapView.intersections[std::min(7, count - 1)].id;
    destinationId = mapView.intersections[std::min(14, count - 1)].id;
    refreshIntersectionCombos();
    mapWidget->setSelectionIds(taxiId, pickupId, destinationId);
    updateSelectionLabels();

    mapWidget->intersectionClicked = [this](int id) { selectIntersection(id); };
    animationTimer.setInterval(16);
    connect(&animationTimer, &QTimer::timeout, this, [this]() { updateAnimation(); });
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(14);

    auto* heading = new QVBoxLayout;
    auto* title = new QLabel("PBL2 - MO PHONG BAN DO GIAO THONG", central);
    title->setObjectName("pageTitle");
    auto* subtitle = new QLabel("Qt Widgets + OOP C++ + thuat toan Dijkstra", central);
    subtitle->setObjectName("subtitle");
    heading->addWidget(title);
    heading->addWidget(subtitle);
    root->addLayout(heading);

    auto* content = new QHBoxLayout;
    content->setSpacing(16);
    mapWidget = new MapWidget(mapView, central);
    content->addWidget(mapWidget, 3);
    auto* controls = new QScrollArea(central);
    controls->setWidgetResizable(true);
    controls->setFrameShape(QFrame::NoFrame);
    controls->setWidget(createControlPanel(controls));
    content->addWidget(controls, 2);
    root->addLayout(content, 1);
    setCentralWidget(central);
    setStyleSheet(
        "QMainWindow, QDialog, QWidget { background: #0f172a; color: #f8fafc; }"
        "QGroupBox { background: #19243a; border: 1px solid #334155; border-radius: 12px;"
        " margin-top: 12px; padding: 14px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }"
        "QLabel#pageTitle { font-size: 23px; font-weight: 700; }"
        "QLabel#subtitle, QLabel#hint { color: #a4b2c7; }"
        "QComboBox, QLineEdit, QTableWidget, QTabWidget::pane { background: #111c30;"
        " border: 1px solid #475569; border-radius: 6px; padding: 7px; }"
        "QComboBox QAbstractItemView { background: #19243a; selection-background-color: #2563eb; }"
        "QPushButton { background: #334155; border: 1px solid #475569; border-radius: 7px;"
        " padding: 9px 12px; font-weight: 600; }"
        "QPushButton:hover { background: #475569; }"
        "QPushButton#primaryButton { background: #2563eb; border-color: #3b82f6; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; }"
        "QPushButton#activeModeButton { background: #16a34a; border-color: #22c55e; }"
        "QPushButton#activeModeButton:hover { background: #15803d; }"
        "QPushButton#dangerButton { background: #7f1d1d; border-color: #ef4444; }"
        "QPushButton#secondaryButton { background: #334155; }"
        "QTableWidget { gridline-color: #334155; }"
        "QHeaderView::section { background: #19243a; padding: 6px; border: 0; }"
        "QTabBar::tab { background: #19243a; padding: 9px 18px; }"
        "QTabBar::tab:selected { background: #2563eb; }");
}

QWidget* MainWindow::createControlPanel(QWidget* parent) {
    auto* panel = new QWidget(parent);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto* tripGroup = new QGroupBox("DIEU PHOI CHUYEN TAXI", panel);
    auto* tripLayout = new QVBoxLayout(tripGroup);
    auto* hint = new QLabel("Chon vai tro, sau do chon giao lo tren ban do.", tripGroup);
    hint->setObjectName("hint");
    hint->setWordWrap(true);
    tripLayout->addWidget(hint);

    taxiCombo = addSelector(tripLayout, "Vi tri taxi");
    pickupCombo = addSelector(tripLayout, "Diem don");
    destinationCombo = addSelector(tripLayout, "Diem den");
    auto* selectTaxiButton = new QPushButton("Chon taxi tren ban do", tripGroup);
    auto* selectPickupButton = new QPushButton("Chon diem don tren ban do", tripGroup);
    auto* selectDestinationButton = new QPushButton("Chon diem den tren ban do", tripGroup);
    tripLayout->addWidget(selectTaxiButton);
    tripLayout->addWidget(selectPickupButton);
    tripLayout->addWidget(selectDestinationButton);
    layout->addWidget(tripGroup);

    auto* routeGroup = new QGroupBox("TIM DUONG", panel);
    auto* routeLayout = new QVBoxLayout(routeGroup);
    auto* routeButtons = new QHBoxLayout;
    auto* shortestButton = new QPushButton("Duong ngan nhat", routeGroup);
    auto* fastestButton = new QPushButton("Duong nhanh nhat", routeGroup);
    shortestButton->setObjectName("primaryButton");
    fastestButton->setObjectName("primaryButton");
    routeButtons->addWidget(shortestButton);
    routeButtons->addWidget(fastestButton);
    routeLayout->addLayout(routeButtons);
    auto* simulateButton = new QPushButton("Chay mo phong taxi", routeGroup);
    simulateButton->setObjectName("primaryButton");
    auto* resetButton = new QPushButton("Dat lai ket qua", routeGroup);
    auto* manageButton = new QPushButton("Quan ly du lieu", routeGroup);
    routeLayout->addWidget(simulateButton);
    routeLayout->addWidget(resetButton);
    routeLayout->addWidget(manageButton);
    layout->addWidget(routeGroup);

    auto* resultGroup = new QGroupBox("KET QUA CHUYEN DI", panel);
    auto* resultLayout = new QVBoxLayout(resultGroup);
    selectionLabel = new QLabel(resultGroup);
    selectionLabel->setWordWrap(true);
    statusLabel = new QLabel("Chon taxi, diem don va dich tren ban do.", resultGroup);
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("color: #22c55e; font-weight: 600;");
    metricsLabel = new QLabel("Chua co ket qua.", resultGroup);
    metricsLabel->setWordWrap(true);
    pathLabel = new QLabel(resultGroup);
    pathLabel->setWordWrap(true);
    pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    resultLayout->addWidget(selectionLabel);
    resultLayout->addWidget(statusLabel);
    resultLayout->addWidget(metricsLabel);
    resultLayout->addWidget(pathLabel);
    layout->addWidget(resultGroup);

    auto* legend = new QLabel(
        "<span style='color:#22c55e'>● Taxi</span> &nbsp; "
        "<span style='color:#f472b6'>● Diem don</span><br>"
        "<span style='color:#ef4444'>● Diem den</span> &nbsp; "
        "<span style='color:#3b82f6'>● Chang den don</span><br>"
        "<span style='color:#facc15'>● Chang cho khach</span>",
        panel);
    layout->addWidget(legend);
    layout->addStretch();

    auto setTarget = [this, selectTaxiButton, selectPickupButton,
                      selectDestinationButton](int target, bool updateStatus = true) {
        mapWidget->selectionTarget = target;
        const auto updateButton = [target](QPushButton* button, int buttonTarget) {
            button->setObjectName(
                target == buttonTarget ? "activeModeButton" : "modeButton");
            button->style()->unpolish(button);
            button->style()->polish(button);
        };
        updateButton(selectTaxiButton, 0);
        updateButton(selectPickupButton, 1);
        updateButton(selectDestinationButton, 2);
        if (updateStatus) {
            statusLabel->setText("Da chon vai tro. Bam vao giao lo tren ban do.");
        }
    };
    connect(selectTaxiButton, &QPushButton::clicked, this, [setTarget]() { setTarget(0); });
    connect(selectPickupButton, &QPushButton::clicked, this, [setTarget]() { setTarget(1); });
    connect(selectDestinationButton, &QPushButton::clicked, this, [setTarget]() { setTarget(2); });
    connect(taxiCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this]() { syncSelections(); });
    connect(pickupCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this]() { syncSelections(); });
    connect(destinationCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this]() { syncSelections(); });
    const auto setRouteMode = [shortestButton, fastestButton](RouteMode mode) {
        shortestButton->setObjectName(
            mode == RouteMode::Shortest ? "activeModeButton" : "modeButton");
        fastestButton->setObjectName(
            mode == RouteMode::Fastest ? "activeModeButton" : "modeButton");
        shortestButton->style()->unpolish(shortestButton);
        shortestButton->style()->polish(shortestButton);
        fastestButton->style()->unpolish(fastestButton);
        fastestButton->style()->polish(fastestButton);
    };
    connect(shortestButton, &QPushButton::clicked, this,
            [this, setRouteMode]() {
                setRouteMode(RouteMode::Shortest);
                calculateRoute(RouteMode::Shortest);
            });
    connect(fastestButton, &QPushButton::clicked, this,
            [this, setRouteMode]() {
                setRouteMode(RouteMode::Fastest);
                calculateRoute(RouteMode::Fastest);
            });
    connect(simulateButton, &QPushButton::clicked, this, [this]() { startSimulation(); });
    connect(resetButton, &QPushButton::clicked, this, [this]() { resetRoute(); });
    connect(manageButton, &QPushButton::clicked, this, [this]() { manageData(); });
    setTarget(0, false);
    setRouteMode(RouteMode::Shortest);
    return panel;
}

QComboBox* MainWindow::addSelector(QVBoxLayout* layout, const QString& label) {
    auto* caption = new QLabel(label, this);
    auto* combo = new QComboBox(this);
    layout->addWidget(caption);
    layout->addWidget(combo);
    return combo;
}

void MainWindow::refreshIntersectionCombos() {
    const int oldTaxi = taxiId;
    const int oldPickup = pickupId;
    const int oldDestination = destinationId;
    auto populate = [this](QComboBox* combo, int preferredId) {
        combo->blockSignals(true);
        combo->clear();
        int selectedIndex = 0;
        for (int i = 0; i < mapView.intersectionCount; ++i) {
            const IntersectionView& item = mapView.intersections[i];
            QString label = QString::number(item.id);
            if (!item.name.empty()) label += " - " + qString(item.name);
            combo->addItem(label, item.id);
            if (item.id == preferredId) selectedIndex = static_cast<int>(i);
        }
        if (mapView.intersectionCount > 0) combo->setCurrentIndex(selectedIndex);
        combo->blockSignals(false);
    };
    populate(taxiCombo, oldTaxi);
    populate(pickupCombo, oldPickup);
    populate(destinationCombo, oldDestination);
    taxiId = currentId(taxiCombo);
    pickupId = currentId(pickupCombo);
    destinationId = currentId(destinationCombo);
    mapWidget->setSelectionIds(taxiId, pickupId, destinationId);
}

int MainWindow::currentId(const QComboBox* combo) {
    return combo->currentData().toInt();
}

void MainWindow::syncSelections() {
    animationTimer.stop();
    mapWidget->taxiRunning = false;
    taxiId = currentId(taxiCombo);
    pickupId = currentId(pickupCombo);
    destinationId = currentId(destinationCombo);
    mapWidget->setSelectionIds(taxiId, pickupId, destinationId);
    routeResult = RouteResult{};
    mapWidget->clearRoute();
    metricsLabel->setText("Chua co ket qua.");
    pathLabel->clear();
    updateSelectionLabels();
    statusLabel->setText("Da thay doi giao lo. Hay tim duong lai.");
}

void MainWindow::updateSelectionLabels() {
    auto nameFor = [this](int id) {
        const auto& items = mapView.intersections;
        const auto itemsEnd = items + mapView.intersectionCount;
        const auto found = std::find_if(items, itemsEnd,
            [id](const IntersectionView& item) { return item.id == id; });
        return found == itemsEnd
            ? QString::number(id)
            : QString("%1 - %2").arg(found->id).arg(qString(found->name));
    };
    selectionLabel->setText(
        "Taxi: " + nameFor(taxiId) + "\nDiem don: " + nameFor(pickupId) +
        "\nDiem den: " + nameFor(destinationId));
}

void MainWindow::selectIntersection(int id) {
    QComboBox* target = mapWidget->selectionTarget == 0 ? taxiCombo
        : mapWidget->selectionTarget == 1 ? pickupCombo
                                        : destinationCombo;
    const int index = target->findData(id);
    if (index >= 0) target->setCurrentIndex(index);
}

void MainWindow::calculateRoute(RouteMode mode) {
    routeResult = routeManager.findTaxiRoute(taxiId, pickupId, destinationId, mode);
    mapWidget->taxiRunning = false;
    animationTimer.stop();
    if (!routeResult.success) {
        mapWidget->clearRoute();
        statusLabel->setText(qString(routeResult.error));
        metricsLabel->setText("Khong co thong tin lo trinh.");
        pathLabel->clear();
        return;
    }

    mapWidget->setRoute(routeResult);
    statusLabel->setText(mode == RouteMode::Fastest
        ? "Da tim hai chang nhanh nhat."
        : "Da tim hai chang ngan nhat.");
    metricsLabel->setText(
        QString("Taxi -> don: %1 km | %2 phut\n"
                "Don -> dich: %3 km | %4 phut\n"
                "Tong: %5 km | %6 phut")
            .arg(number(routeResult.firstLegDistance))
            .arg(number(routeResult.firstLegTime))
            .arg(number(routeResult.secondLegDistance))
            .arg(number(routeResult.secondLegTime))
            .arg(number(routeResult.totalDistance))
            .arg(number(routeResult.totalTime)));
    QStringList path;
    for (int i = 0; i < routeResult.intersectionCount; ++i)
        path.push_back(QString::number(routeResult.intersectionIds[i]));
    pathLabel->setText("Lo trinh: " + path.join(" -> "));
}

void MainWindow::startSimulation() {
    if (!routeResult.success || routeResult.intersectionCount < 2) {
        statusLabel->setText("Hay tim duong truoc khi mo phong.");
        return;
    }
    mapWidget->taxiRunning = true;
    animationTimer.start();
    taxiTimer.start();
    statusLabel->setText(routeResult.firstLegEdgeCount > 0
        ? "Taxi dang den diem don khach."
        : "Taxi dang cho khach.");
}

void MainWindow::updateAnimation() {
    const double duration = std::max(
        1.0, static_cast<double>(routeResult.intersectionCount - 1) * 1.1);
    const double progress = taxiTimer.elapsed() / (duration * 1000.0);
    mapWidget->setAnimationProgress(progress);
    if (progress >= 1.0) {
        animationTimer.stop();
        mapWidget->taxiRunning = false;
        mapWidget->setAnimationProgress(1.0);
        statusLabel->setText("Taxi da dua khach den noi.");
    } else {
        const double edgePosition =
            progress * static_cast<double>(routeResult.intersectionCount - 1);
        statusLabel->setText(edgePosition < routeResult.firstLegEdgeCount
            ? "Taxi dang den diem don khach."
            : "Taxi dang cho khach.");
    }
}

void MainWindow::resetRoute() {
    animationTimer.stop();
    mapWidget->taxiRunning = false;
    mapWidget->clearRoute();
    routeResult = RouteResult{};
    metricsLabel->setText("Chua co ket qua.");
    pathLabel->clear();
    statusLabel->setText("Da xoa ket qua tim duong.");
}

void MainWindow::manageData() {
    animationTimer.stop();
    mapWidget->taxiRunning = false;
    ManagementDialog dialog(routeManager, this);
    dialog.exec();
    routeResult = RouteResult{};
    mapWidget->clearRoute();
    refreshIntersectionCombos();
    updateSelectionLabels();
    metricsLabel->setText("Chua co ket qua.");
    pathLabel->clear();
    statusLabel->setText("Du lieu ban do da duoc cap nhat.");
}
}

#endif
