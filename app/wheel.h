// SPDX-License-Identifier: GPL-3.0-only

#ifndef T150_CONTROL_WHEEL_H
#define T150_CONTROL_WHEEL_H

#include <QList>
#include <QString>

enum WheelModel { T150, TMX, T300RS, T248, WheelModelCount };

enum WheelField {
    Rotation, Gain, AutoCenter, HardwareCenter, Spring, Damper, WheelFieldCount
};

struct WheelSettings {
    int values[WheelFieldCount];

    int &operator[](WheelField field) { return values[field]; }
    int operator[](WheelField field) const { return values[field]; }
};

const char *wheelModelName(WheelModel model);
int minimumRotation(WheelModel model);
int maximumRotation(WheelModel model);
bool hasHardwareCentering(WheelModel model);
WheelSettings defaultWheelSettings(WheelModel model);
int forceFromPercent(int percent);

struct WheelDevice {
    QString path;
    WheelModel model;
    int maxRotation;

    QString id() const;
    bool read(WheelSettings &settings, QString &error) const;
    bool apply(const WheelSettings &settings, QString &error) const;

    static QList<WheelDevice> discover(const QString &driversDirectory);
};

#endif
