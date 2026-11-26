// SPDX-License-Identifier: GPL-3.0-only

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
    QList<GuideSection> guide;
    QStringList notes;
};

QList<GamePreset> loadGamePresets(WheelModel model, QString &error);

struct CustomProfile {
    QString name;
    QString gameId;
    WheelSettings wheel;
};

QList<CustomProfile> loadCustomProfiles(WheelModel model);
bool saveCustomProfile(WheelModel model, const CustomProfile &profile);
bool removeCustomProfile(WheelModel model, const QString &name);

#endif
