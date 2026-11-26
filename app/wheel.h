#ifndef T150_CONTROL_WHEEL_H
#define T150_CONTROL_WHEEL_H

#include <QList>
#include <QString>

enum WheelField {
    Rotation, Gain, AutoCenter, HardwareCenter, Spring, Damper, WheelFieldCount
};

struct WheelSettings {
    int values[WheelFieldCount];

    int &operator[](WheelField field) { return values[field]; }
    int operator[](WheelField field) const { return values[field]; }
};

WheelSettings defaultWheelSettings();
int minimumRotation();

struct WheelDevice {
    QString path;
    QString name;
    int maxRotation;

    QString id() const;
    bool read(WheelSettings &settings, QString &error) const;
    bool apply(const WheelSettings &settings, QString &error) const;

    static QList<WheelDevice> discover(const QString &driverDirectory);
};

#endif
