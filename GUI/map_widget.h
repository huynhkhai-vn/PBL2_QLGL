#ifndef GUI_MAP_WIDGET_H
#define GUI_MAP_WIDGET_H

#include "gui_utils.h"
#include "BLL/route_manager.h"

#include <QColor>
#include <QEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QToolTip>
#include <QWheelEvent>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace gui {
class MapWidget final : public QWidget {
    public:
        explicit MapWidget(const MapView& mapView, QWidget* parent = nullptr);

        void setSelectionIds(int taxiId, int pickupId, int destinationId);

        void setRoute(const RouteResult& route);

        void clearRoute();

        void setAnimationProgress(double progress);

        std::function<void(int)> intersectionClicked;
        int selectionTarget = 0;
        bool taxiRunning = false;

    protected:
        void paintEvent(QPaintEvent*) override;

        void wheelEvent(QWheelEvent* event) override;

        void mousePressEvent(QMouseEvent* event) override;

        void mouseMoveEvent(QMouseEvent* event) override;

        void mouseReleaseEvent(QMouseEvent* event) override;

        void leaveEvent(QEvent* event) override;

    private:
        QPointF pointFor(int id, const QRectF& mapRect) const;

        static qreal distanceToSegment(
            const QPointF& point,
            const QPointF& start,
            const QPointF& end);

        const MapView& mapView;
        int routeIntersections[ROUTE_MANAGER_MAX_ROUTE_INTERSECTIONS]{};
        int routeIntersectionCount = 0;
        int routeRoads[ROUTE_MANAGER_MAX_ROUTE_ROADS]{};
        int routeRoadCount = 0;
        int firstLegEdgeCount = 0;
        int taxiId = -1;
        int pickupId = -1;
        int destinationId = -1;
        qreal zoom = 1.0;
        QPointF pan;
        QPointF lastMousePosition;
        double animationProgress = 0.0;
        bool taxiVisible = false;
        bool dragging = false;
        int hoveredIntersectionId = -1;
        int hoveredRoadId = -1;
};

MapWidget::MapWidget(const MapView& mapView, QWidget* parent)
    : QWidget(parent), mapView(mapView) {
    setMinimumSize(520, 500);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
}

void MapWidget::setSelectionIds(int taxiId, int pickupId, int destinationId) {
    this->taxiId = taxiId;
    this->pickupId = pickupId;
    this->destinationId = destinationId;
    update();
}

void MapWidget::setRoute(const RouteResult& route) {
    std::copy_n(route.intersectionIds, route.intersectionCount, routeIntersections);
    routeIntersectionCount = route.intersectionCount;
    std::copy_n(route.roadIds, route.roadCount, routeRoads);
    routeRoadCount = route.roadCount;
    firstLegEdgeCount = route.firstLegEdgeCount;
    update();
}

void MapWidget::clearRoute() {
    routeIntersectionCount = 0;
    routeRoadCount = 0;
    firstLegEdgeCount = 0;
    taxiVisible = false;
    update();
}

void MapWidget::setAnimationProgress(double progress) {
    animationProgress = std::clamp(progress, 0.0, 1.0);
    taxiVisible = routeIntersectionCount > 0;
    update();
}

void MapWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), backgroundColor);

    const QRectF canvas = rect().adjusted(12, 12, -12, -12);
    painter.setPen(Qt::NoPen);
    painter.setBrush(panelColor);
    painter.drawRoundedRect(canvas, 14, 14);

    const QRectF mapRect = canvas.adjusted(20, 20, -20, -20);
    painter.save();
    painter.setClipRect(mapRect);

    for (int roadIndex = 0; roadIndex < mapView.roadCount; ++roadIndex) {
        const RoadView& road = mapView.roads[roadIndex];
        const QPointF start = pointFor(road.startId, mapRect);
        const QPointF end = pointFor(road.endId, mapRect);
        bool firstLeg = false;
        bool secondLeg = false;
        for (int i = 0; i < routeRoadCount; ++i) {
            if (routeRoads[i] == road.id) {
                if (i < firstLegEdgeCount) firstLeg = true;
                else secondLeg = true;
            }
        }

        const QColor color = firstLeg ? blueColor : (secondLeg ? yellowColor : roadColor);
        const bool hovered = road.id == hoveredRoadId;
        const QColor drawColor = hovered ? QColor("#38bdf8") : color;
        if (hovered) {
            painter.setPen(QPen(QColor(56, 189, 248, 70), 8.0));
            painter.drawLine(start, end);
        }
        QPen pen(drawColor, hovered ? 3.5 : (firstLeg || secondLeg ? 4.0 : 1.6));
        painter.setPen(pen);
        painter.drawLine(start, end);
        if (firstLeg || secondLeg) {
            painter.setPen(color);
            painter.drawText((start + end) / 2 + QPointF(4, -5), number(road.distance));
        }
    }

    for (int nodeIndex = 0; nodeIndex < mapView.intersectionCount; ++nodeIndex) {
        const IntersectionView& node = mapView.intersections[nodeIndex];
        const QPointF point = pointFor(node.id, mapRect);
        QColor color = blueColor;
        if (node.id == taxiId) color = greenColor;
        if (node.id == pickupId) color = pickupColor;
        if (node.id == destinationId) color = redColor;
        if (std::find(routeIntersections, routeIntersections + routeIntersectionCount,
                    node.id) != routeIntersections + routeIntersectionCount &&
            node.id != taxiId && node.id != pickupId && node.id != destinationId) {
            color = yellowColor;
        }

        const bool named = !node.name.empty();
        const qreal radius = named || node.id == taxiId || node.id == pickupId ||
                node.id == destinationId
            ? 9.0
            : 4.0;
        if (node.id == hoveredIntersectionId) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(56, 189, 248, 70));
            painter.drawEllipse(point, radius + 7.0, radius + 7.0);
        }
        painter.setPen(QPen(Qt::white, 1));
        painter.setBrush(named || node.id == taxiId || node.id == pickupId ||
                                node.id == destinationId
                            ? color
                            : mutedColor);
        painter.drawEllipse(point, radius, radius);
        if (named) {
            painter.setPen(Qt::white);
            painter.drawText(point + QPointF(12, -5),
                            QString::number(node.id) + " " + qString(node.name));
        }
    }

    if (taxiRunning && taxiVisible && routeIntersectionCount > 1) {
        const double segmentPosition = std::min(
            animationProgress * static_cast<double>(routeIntersectionCount - 1),
            static_cast<double>(routeIntersectionCount - 1) - 0.0001);
        const int segment = static_cast<int>(std::max(0.0, std::floor(segmentPosition)));
        const qreal amount = segmentPosition - static_cast<double>(segment);
        const QPointF start = pointFor(routeIntersections[segment], mapRect);
        const QPointF end = pointFor(
            routeIntersections[std::min(segment + 1, routeIntersectionCount - 1)],
            mapRect);
        const QPointF taxiPoint = start + (end - start) * amount;
        painter.setPen(QPen(Qt::black, 1));
        painter.setBrush(yellowColor);
        painter.drawEllipse(taxiPoint, 7, 7);
    }

    painter.restore();
    painter.setPen(mutedColor);
    painter.drawText(QRectF(24, height() - 30, width() - 48, 20),
                    Qt::AlignLeft | Qt::AlignVCenter,
                    "Lan chuot de zoom | Keo chuot phai de di chuyen ban do");
}

void MapWidget::wheelEvent(QWheelEvent* event) {
    const QPointF anchor = event->position();
    const qreal nextZoom = std::clamp(
        zoom * std::pow(1.2, event->angleDelta().y() / 120.0), 0.75, 4.0);
    const qreal ratio = nextZoom / zoom;
    const QPointF center = rect().center();
    pan = anchor - center - (anchor - center - pan) * ratio;
    zoom = nextZoom;
    update();
    event->accept();
}

void MapWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::RightButton) {
        dragging = true;
        lastMousePosition = event->position();
        return;
    }
    if (event->button() != Qt::LeftButton || taxiRunning) return;

    const QRectF mapRect = rect().adjusted(32, 32, -32, -32);
    qreal nearestDistance = std::numeric_limits<qreal>::max();
    int nearestId = -1;
    for (int nodeIndex = 0; nodeIndex < mapView.intersectionCount; ++nodeIndex) {
        const IntersectionView& node = mapView.intersections[nodeIndex];
        const QPointF point = pointFor(node.id, mapRect);
        const qreal distance = QLineF(point, event->position()).length();
        if (distance <= 18 && distance < nearestDistance) {
            nearestDistance = distance;
            nearestId = node.id;
        }
    }
    if (nearestId != -1 && intersectionClicked) intersectionClicked(nearestId);
}

void MapWidget::mouseMoveEvent(QMouseEvent* event) {
    if (dragging) {
        pan += event->position() - lastMousePosition;
        lastMousePosition = event->position();
        hoveredIntersectionId = -1;
        hoveredRoadId = -1;
        setToolTip(QString());
        update();
        return;
    }

    const QRectF mapRect = rect().adjusted(12, 12, -12, -12)
        .adjusted(20, 20, -20, -20);
    int nextHoveredIntersectionId = -1;
    qreal nearestIntersectionDistance =
        std::numeric_limits<qreal>::max();

    for (int nodeIndex = 0; nodeIndex < mapView.intersectionCount; ++nodeIndex) {
        const IntersectionView& node = mapView.intersections[nodeIndex];
        const QPointF point = pointFor(node.id, mapRect);
        const qreal distance = QLineF(point, event->position()).length();
        if (distance <= 18 && distance < nearestIntersectionDistance) {
            nearestIntersectionDistance = distance;
            nextHoveredIntersectionId = node.id;
        }
    }

    int nextHoveredRoadId = -1;
    qreal nearestRoadDistance = std::numeric_limits<qreal>::max();
    if (nextHoveredIntersectionId == -1) {
        for (int roadIndex = 0; roadIndex < mapView.roadCount; ++roadIndex) {
            const RoadView& road = mapView.roads[roadIndex];
            const QPointF start = pointFor(road.startId, mapRect);
            const QPointF end = pointFor(road.endId, mapRect);
            const qreal distance = distanceToSegment(
                event->position(), start, end);
            if (distance <= 6 && distance < nearestRoadDistance) {
                nearestRoadDistance = distance;
                nextHoveredRoadId = road.id;
            }
        }
    }

    QString tooltipText;
    if (nextHoveredIntersectionId != -1) {
        const IntersectionView& node =
            mapView.intersections[
                std::find_if(
                    mapView.intersections,
                    mapView.intersections + mapView.intersectionCount,
                    [nextHoveredIntersectionId](const IntersectionView& item) {
                        return item.id == nextHoveredIntersectionId;
                    }) - mapView.intersections];
        tooltipText =
            "Giao lo #" + QString::number(node.id) +
            "\nTen: " + qString(node.name) +
            "\nToa do: (" + QString::number(node.x, 'f', 2) +
            ", " + QString::number(node.y, 'f', 2) + ")";
    } else if (nextHoveredRoadId != -1) {
        const RoadView& road =
            mapView.roads[
                std::find_if(
                    mapView.roads,
                    mapView.roads + mapView.roadCount,
                    [nextHoveredRoadId](const RoadView& item) {
                        return item.id == nextHoveredRoadId;
                    }) - mapView.roads];
        tooltipText =
            "Duong #" + QString::number(road.id) +
            "\nTu giao lo: " + QString::number(road.startId) +
            "\nDen giao lo: " + QString::number(road.endId) +
            "\nThoi gian: " + QString::number(road.time, 'f', 2) +
            "\nKhoang cach: " + QString::number(road.distance, 'f', 2);
    }
    setToolTip(tooltipText);
    if (tooltipText.isEmpty()) {
        QToolTip::hideText();
    } else {
        QToolTip::showText(
            event->globalPosition().toPoint(), tooltipText, this);
    }

    if (hoveredIntersectionId != nextHoveredIntersectionId ||
        hoveredRoadId != nextHoveredRoadId) {
        hoveredIntersectionId = nextHoveredIntersectionId;
        hoveredRoadId = nextHoveredRoadId;
        update();
    }
}

void MapWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::RightButton) dragging = false;
}

void MapWidget::leaveEvent(QEvent*) {
    if (hoveredIntersectionId != -1 || hoveredRoadId != -1) {
        hoveredIntersectionId = -1;
        hoveredRoadId = -1;
        setToolTip(QString());
        QToolTip::hideText();
        update();
    }
}

qreal MapWidget::distanceToSegment(
    const QPointF& point,
    const QPointF& start,
    const QPointF& end) {
    const QPointF segment = end - start;
    const qreal lengthSquared =
        segment.x() * segment.x() + segment.y() * segment.y();
    if (lengthSquared == 0) {
        return QLineF(point, start).length();
    }

    const qreal projection =
        ((point.x() - start.x()) * segment.x() +
         (point.y() - start.y()) * segment.y()) / lengthSquared;
    const qreal t = std::clamp(projection, 0.0, 1.0);
    const QPointF closest(
        start.x() + segment.x() * t,
        start.y() + segment.y() * t);
    return QLineF(point, closest).length();
}

QPointF MapWidget::pointFor(int id, const QRectF& mapRect) const {
    const auto found = std::find_if(
        mapView.intersections, mapView.intersections + mapView.intersectionCount,
        [id](const IntersectionView& item) { return item.id == id; });
    if (found == mapView.intersections + mapView.intersectionCount) return QPointF();

    double minX = found->x;
    double maxX = found->x;
    double minY = found->y;
    double maxY = found->y;
    for (int i = 0; i < mapView.intersectionCount; ++i) {
        const IntersectionView& item = mapView.intersections[i];
        minX = std::min(minX, item.x);
        maxX = std::max(maxX, item.x);
        minY = std::min(minY, item.y);
        maxY = std::max(maxY, item.y);
    }
    const double xRange = std::max(1.0, maxX - minX);
    const double yRange = std::max(1.0, maxY - minY);
    const QPointF base(
        mapRect.left() + 24 + (found->x - minX) / xRange * (mapRect.width() - 48),
        mapRect.bottom() - 24 - (found->y - minY) / yRange * (mapRect.height() - 48));
    const QPointF center = mapRect.center();
    return center + (base - center) * zoom + pan;
}
}

#endif
