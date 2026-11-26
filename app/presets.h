#ifndef T150_CONTROL_PRESETS_H
#define T150_CONTROL_PRESETS_H

#include "wheel.h"

#include <QPair>
#include <QStringList>
#include <QUrl>

struct GuideSection {
    QString name;
    QList<QPair<QString, QString> > settings;
};

struct GamePreset {
    QString id;
    QString name;
    QUrl source;
    WheelSettings wheel;
    int tmxRotation;
    QList<GuideSection> guide;
    QStringList notes;
};

QList<GamePreset> loadGamePresets(QString &error);

struct CustomProfile {
    QString name;
    QString gameId;
    WheelSettings wheel;
};

QList<CustomProfile> loadCustomProfiles();
bool saveCustomProfile(const CustomProfile &profile);
bool removeCustomProfile(const QString &name);

#endif
