#ifndef GUI_MANAGEMENT_DIALOG_H
#define GUI_MANAGEMENT_DIALOG_H

#include "gui_utils.h"
#include "BLL/route_manager.h"

#include <QAbstractItemView>
#include <QDialog>
#include <QDoubleValidator>
#include <QFormLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStringList>

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

namespace gui {
    enum class EntityType { Intersection, Road };
    enum class FormAction { Add, Edit };

    struct ManagementPage {
        QTableWidget* table = nullptr;
        std::vector<QLineEdit*> fields;
        QPushButton* addButton = nullptr;
        QPushButton* editButton = nullptr;
        QLabel* modeLabel = nullptr;
        FormAction action = FormAction::Add;
        int editingId = -1;
    };

class ManagementDialog final : public QDialog {
    public:
        explicit ManagementDialog(RouteManager& routeManager, QWidget* parent = nullptr);

    private:
        QWidget* createPage(EntityType type, QTabWidget*);

        ManagementPage& pageFor(EntityType type);

        void setAction(EntityType type, FormAction action);

        void clearFields(EntityType type);

        void loadSelected(EntityType type);

        void refreshPage(EntityType type);

        void save(EntityType type);

        void removeSelected(EntityType type);

        RouteManager& routeManager;
        ManagementPage intersectionPage;
        ManagementPage roadPage;
};


ManagementDialog::ManagementDialog(RouteManager& routeManager, QWidget* parent)
    : QDialog(parent), routeManager(routeManager) {
    setWindowTitle("Quan ly giao lo va duong");
    resize(900, 620);
    auto* layout = new QVBoxLayout(this);
    auto* tabs = new QTabWidget(this);
    layout->addWidget(tabs);
    QWidget* intersectionTab = createPage(EntityType::Intersection, tabs);
    QWidget* roadTab = createPage(EntityType::Road, tabs);
    tabs->addTab(intersectionTab, "Giao lo");
    tabs->addTab(roadTab, "Duong");

    auto* closeButton = new QPushButton("Dong", this);
    closeButton->setObjectName("secondaryButton");
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeButton, 0, Qt::AlignRight);
    refreshPage(EntityType::Intersection);
    refreshPage(EntityType::Road);
}

QWidget* ManagementDialog::createPage(EntityType type, QTabWidget*) {
    auto* pageWidget = new QWidget;
    auto* layout = new QHBoxLayout(pageWidget);
    auto* table = new QTableWidget(pageWidget);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->setVisible(false);
    layout->addWidget(table, 3);

    auto* editorPanel = new QWidget(pageWidget);
    auto* editorLayout = new QVBoxLayout(editorPanel);
    auto* form = new QFormLayout;
    ManagementPage& page = type == EntityType::Intersection
        ? intersectionPage
        : roadPage;
    page.table = table;
    const QStringList labels = type == EntityType::Intersection
        ? QStringList{"ID giao lo", "Ten", "Toa do X", "Toa do Y"}
        : QStringList{"ID duong", "ID dau", "ID cuoi", "Thoi gian", "Khoang cach"};
    for (const QString& label : labels) {
        auto* field = new QLineEdit(editorPanel);
        if (label == "ID giao lo" || label == "ID duong" ||
            label == "ID dau" || label == "ID cuoi") {
            field->setValidator(new QIntValidator(
                1, std::numeric_limits<int>::max(), field));
        } else if (label != "Ten") {
            field->setValidator(new QDoubleValidator(field));
        }
        page.fields.push_back(field);
        form->addRow(label, field);
    }
    editorLayout->addLayout(form);

    auto* addButton = new QPushButton("Them moi", editorPanel);
    auto* editButton = new QPushButton("Cap nhat", editorPanel);
    auto* saveButton = new QPushButton("Luu thay doi", editorPanel);
    auto* deleteButton = new QPushButton("Xoa", editorPanel);
    auto* modeLabel = new QLabel("Che do: Them moi", editorPanel);
    deleteButton->setObjectName("dangerButton");
    page.addButton = addButton;
    page.editButton = editButton;
    page.modeLabel = modeLabel;
    editorLayout->addWidget(modeLabel);
    editorLayout->addWidget(addButton);
    editorLayout->addWidget(editButton);
    editorLayout->addWidget(saveButton);
    editorLayout->addWidget(deleteButton);
    editorLayout->addStretch();
    layout->addWidget(editorPanel, 2);
    setAction(type, FormAction::Add);

    connect(table, &QTableWidget::itemSelectionChanged, this, [this, type]() {
        loadSelected(type);
    });
    connect(addButton, &QPushButton::clicked, this, [this, type]() {
        setAction(type, FormAction::Add);
        clearFields(type);
    });
    connect(editButton, &QPushButton::clicked, this, [this, type]() {
        ManagementPage& current = pageFor(type);
        if (current.table->currentRow() < 0) {
            QMessageBox::information(this, "Chua chon", "Hay chon mot dong trong danh sach.");
            return;
        }
        setAction(type, FormAction::Edit);
        loadSelected(type);
    });
    connect(saveButton, &QPushButton::clicked, this, [this, type]() { save(type); });
    connect(deleteButton, &QPushButton::clicked, this, [this, type]() {
        removeSelected(type);
    });
    return pageWidget;
}

ManagementPage& ManagementDialog::pageFor(EntityType type) {
    return type == EntityType::Intersection ? intersectionPage : roadPage;
}

void ManagementDialog::setAction(EntityType type, FormAction action) {
    ManagementPage& page = pageFor(type);
    page.action = action;
    page.fields[0]->setReadOnly(action == FormAction::Edit);
    const bool adding = action == FormAction::Add;
    page.addButton->setObjectName(adding ? "activeModeButton" : "modeButton");
    page.editButton->setObjectName(adding ? "modeButton" : "activeModeButton");
    page.modeLabel->setText(adding ? "Che do: Them moi" : "Che do: Cap nhat");
    page.addButton->style()->unpolish(page.addButton);
    page.addButton->style()->polish(page.addButton);
    page.editButton->style()->unpolish(page.editButton);
    page.editButton->style()->polish(page.editButton);
}

void ManagementDialog::clearFields(EntityType type) {
    ManagementPage& page = pageFor(type);
    for (QLineEdit* field : page.fields) field->clear();
    page.table->clearSelection();
    page.editingId = -1;
    setAction(type, FormAction::Add);
}

void ManagementDialog::loadSelected(EntityType type) {
    ManagementPage& page = pageFor(type);
    const int row = page.table->currentRow();
    if (row < 0) return;
    const int id = page.table->item(row, 0)->text().toInt();
    if (type == EntityType::Intersection) {
        const MapView& view = routeManager.getMapView();
        const auto& items = view.intersections;
        const auto itemsEnd = items + view.intersectionCount;
        const auto found = std::find_if(items, itemsEnd,
            [id](const IntersectionView& item) { return item.id == id; });
        if (found == itemsEnd) return;
        page.fields[0]->setText(QString::number(found->id));
        page.fields[1]->setText(qString(found->name));
        page.fields[2]->setText(number(found->x));
        page.fields[3]->setText(number(found->y));
    } else {
        const MapView& view = routeManager.getMapView();
        const auto& items = view.roads;
        const auto itemsEnd = items + view.roadCount;
        const auto found = std::find_if(items, itemsEnd,
            [id](const RoadView& item) { return item.id == id; });
        if (found == itemsEnd) return;
        page.fields[0]->setText(QString::number(found->id));
        page.fields[1]->setText(QString::number(found->startId));
        page.fields[2]->setText(QString::number(found->endId));
        page.fields[3]->setText(number(found->time));
        page.fields[4]->setText(number(found->distance));
    }
    page.action = FormAction::Edit;
    page.editingId = id;
    page.fields[0]->setReadOnly(true);
    setAction(type, FormAction::Edit);
}

void ManagementDialog::refreshPage(EntityType type) {
    ManagementPage& page = pageFor(type);
    page.table->setRowCount(0);
    if (type == EntityType::Intersection) {
        page.table->setColumnCount(4);
        page.table->setHorizontalHeaderLabels({"ID", "Ten", "X", "Y"});
        const MapView& view = routeManager.getMapView();
        for (int i = 0; i < view.intersectionCount; ++i) {
            const IntersectionView& item = view.intersections[i];
            const int row = page.table->rowCount();
            page.table->insertRow(row);
            const QStringList values = {
                QString::number(item.id), qString(item.name), number(item.x), number(item.y)};
            for (int column = 0; column < values.size(); ++column)
                page.table->setItem(row, column, new QTableWidgetItem(values[column]));
        }
    } else {
        page.table->setColumnCount(5);
        page.table->setHorizontalHeaderLabels({"ID", "ID dau", "ID cuoi", "Thoi gian", "Khoang cach"});
        const MapView& view = routeManager.getMapView();
        for (int i = 0; i < view.roadCount; ++i) {
            const RoadView& item = view.roads[i];
            const int row = page.table->rowCount();
            page.table->insertRow(row);
            const QStringList values = {
                QString::number(item.id), QString::number(item.startId),
                QString::number(item.endId), number(item.time), number(item.distance)};
            for (int column = 0; column < values.size(); ++column)
                page.table->setItem(row, column, new QTableWidgetItem(values[column]));
        }
    }
    page.table->resizeColumnsToContents();
}

void ManagementDialog::save(EntityType type) {
    ManagementPage& page = pageFor(type);
    const auto& fields = page.fields;
    int id = 0;
    if (!parsePositiveInt(fields[0]->text(), id)) {
        QMessageBox::warning(this, "Du lieu khong hop le", "ID phai la so nguyen duong.");
        return;
    }

    std::string error;
    bool success = false;
    if (type == EntityType::Intersection) {
        double x = 0.0;
        double y = 0.0;
        if (fields[1]->text().trimmed().isEmpty() ||
            fields[1]->text().contains('|') ||
            !parseFiniteDouble(fields[2]->text(), x) ||
            !parseFiniteDouble(fields[3]->text(), y)) {
            QMessageBox::warning(this, "Du lieu khong hop le",
                                "Ten va toa do giao lo khong hop le.");
            return;
        }
        const IntersectionView item{id, fields[1]->text().toStdString(), x, y};
        success = page.action == FormAction::Add
            ? routeManager.addIntersection(item, error)
            : routeManager.updateIntersection(page.editingId, item, error);
    } else {
        int startId = 0;
        int endId = 0;
        double time = 0.0;
        double distance = 0.0;
        if (!parsePositiveInt(fields[1]->text(), startId) ||
            !parsePositiveInt(fields[2]->text(), endId) ||
            !parseFiniteDouble(fields[3]->text(), time) ||
            !parseFiniteDouble(fields[4]->text(), distance)) {
            QMessageBox::warning(this, "Du lieu khong hop le",
                                "Hay kiem tra ID giao lo, thoi gian va khoang cach.");
            return;
        }
        const RoadView item{id, startId, endId, time, distance};
        success = page.action == FormAction::Add
            ? routeManager.addRoad(item, error)
            : routeManager.updateRoad(page.editingId, item, error);
    }

    if (!success) {
        QMessageBox::warning(this, "Khong the luu", qString(error));
        return;
    }
    refreshPage(type);
    if (type == EntityType::Intersection) refreshPage(EntityType::Road);
    clearFields(type);
    page.action = FormAction::Add;
    QMessageBox::information(this, "Thanh cong", "Da cap nhat ban do va luu vao file.");
}

void ManagementDialog::removeSelected(EntityType type) {
    ManagementPage& page = pageFor(type);
    const int row = page.table->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Chua chon", "Hay chon mot dong trong danh sach.");
        return;
    }
    const int id = page.table->item(row, 0)->text().toInt();
    const QString message = type == EntityType::Intersection
        ? "Xoa giao lo nay cung se xoa cac duong noi voi no. Tiep tuc?"
        : "Ban co chac muon xoa duong nay?";
    if (QMessageBox::question(this, "Xac nhan xoa", message) != QMessageBox::Yes) return;

    std::string error;
    const bool success = type == EntityType::Intersection
        ? routeManager.removeIntersection(id, error)
        : routeManager.removeRoad(id, error);
    if (!success) {
        QMessageBox::warning(this, "Khong the xoa", qString(error));
        return;
    }
    refreshPage(type);
    if (type == EntityType::Intersection) refreshPage(EntityType::Road);
    clearFields(type);
    page.action = FormAction::Add;
    QMessageBox::information(this, "Thanh cong", "Da cap nhat ban do va luu vao file.");
}
}

#endif
