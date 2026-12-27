#ifndef GUI_UTILS_H
#define GUI_UTILS_H

#include <QColor>
#include <QString>

#include <cmath>
#include <string>

namespace gui {
    inline const QColor backgroundColor("#0f172a");
    inline const QColor panelColor("#19243a");
    inline const QColor roadColor("#4b5b74");
    inline const QColor blueColor("#3b82f6");
    inline const QColor pickupColor("#f472b6");
    inline const QColor greenColor("#22c55e");
    inline const QColor redColor("#ef4444");
    inline const QColor yellowColor("#facc15");
    inline const QColor mutedColor("#a4b2c7");

    inline QString qString(const std::string& value) {
        return QString::fromUtf8(value.c_str());
    }

    inline QString number(double value) {
        return QString::number(value, 'f', 2);
    }

    inline bool parsePositiveInt(const QString& text, int& value) {
        bool ok = false;
        value = text.trimmed().toInt(&ok);
        return ok && value > 0;
    }

    inline bool parseFiniteDouble(const QString& text, double& value) {
        bool ok = false;
        value = text.trimmed().toDouble(&ok);
        return ok && std::isfinite(value);
    }
}

#endif
