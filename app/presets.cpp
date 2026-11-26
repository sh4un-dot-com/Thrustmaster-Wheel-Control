// SPDX-License-Identifier: GPL-3.0-only

#include "presets.h"

#include <QFile>
#include <QSettings>
#include <QVariant>
#include <QXmlStreamReader>

namespace {
int attribute(QXmlStreamReader &xml, const char *key, int low, int high)
{
    bool ok = false;
    const int value = xml.attributes().value(QLatin1String(key)).toString().toInt(&ok);
    if (!ok || value < low || value > high)
        xml.raiseError(QString("Invalid %1 in game preset.").arg(QLatin1String(key)));
    return value;
}

GuideSection readSection(QXmlStreamReader &xml)
{
    GuideSection group;
    group.name = xml.attributes().value("name").toString();
    while (xml.readNextStartElement()) {
        if (xml.name() == QLatin1String("setting")) {
            const QString name = xml.attributes().value("name").toString();
            const QString value = xml.readElementText();
            group.settings.append(qMakePair(name, value));
        } else {
            xml.skipCurrentElement();
        }
    }
    return group;
}

GamePreset readGame(QXmlStreamReader &xml, WheelModel model)
{
    GamePreset game;
    game.id = xml.attributes().value("id").toString();
    game.name = xml.attributes().value("name").toString();
    QString source = xml.attributes().value("source").toString();
    if (source.isEmpty() && hasHardwareCentering(model))
        source = QString("https://www.briankoponen.com/%1-thrustmaster-tmx-t150-settings/").arg(game.id);
    game.source = QUrl(source);
    game.wheel = defaultWheelSettings(model);
    bool hasWheel = false;
    while (xml.readNextStartElement()) {
        if (xml.name() == QLatin1String("wheel")) {
            hasWheel = true;
            // Guides can leave rotation to the car instead of prescribing a fixed angle.
            if (xml.attributes().value("rotation") == QLatin1String("current"))
                game.wheel[Rotation] = 0;
            else if (model == TMX && xml.attributes().hasAttribute("tmx-rotation"))
                game.wheel[Rotation] = attribute(xml, "tmx-rotation", 1, 900);
            else
                game.wheel[Rotation] = attribute(xml, "rotation", 1, 1080);
            const int gain = attribute(xml, "gain", 0, 100);
            game.wheel[Gain] = forceFromPercent(gain);
            game.wheel[Spring] = attribute(xml, "spring", 0, 100);
            game.wheel[Damper] = attribute(xml, "damper", 0, 100);
            xml.skipCurrentElement();
        } else if (xml.name() == QLatin1String("group")) {
            game.guide.append(readSection(xml));
        } else if (xml.name() == QLatin1String("note")) {
            game.notes.append(xml.readElementText());
        } else {
            xml.skipCurrentElement();
        }
    }
    if (!xml.hasError() && (game.id.isEmpty() || game.name.isEmpty() || !hasWheel || game.guide.isEmpty()
                           || game.source.scheme() != "https" || game.source.host() != "www.briankoponen.com"))
        xml.raiseError(QString("Incomplete game preset %1.").arg(game.id));
    return game;
}

QString profileKey(const QString &name)
{
    return QString::fromLatin1(name.toCaseFolded().toUtf8().toHex());
}

void beginProfileGroup(QSettings &config, WheelModel model)
{
    config.beginGroup("profiles");
    // Keep the existing shared T150/TMX profile directory.
    if (!hasHardwareCentering(model))
        config.beginGroup(QLatin1String(wheelModelName(model)));
}
}

QList<GamePreset> loadGamePresets(WheelModel model, QString &error)
{
    const char *resource = ":/t150/game-presets.xml";
    if (model == T300RS)
        resource = ":/t150/game-presets-t300rs.xml";
    if (model == T248)
        resource = ":/t150/game-presets-t248.xml";
    QFile file{QLatin1String(resource)};
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return QList<GamePreset>();
    }
    QXmlStreamReader xml(&file);
    QList<GamePreset> games;
    if (xml.readNextStartElement() && xml.name() == QLatin1String("presets")) {
        while (xml.readNextStartElement()) {
            if (xml.name() == QLatin1String("game"))
                games.append(readGame(xml, model));
            else
                xml.skipCurrentElement();
        }
    } else {
        xml.raiseError("Missing game presets.");
    }
    if (xml.hasError()) {
        error = xml.errorString();
        games.clear();
    }
    return games;
}

QList<CustomProfile> loadCustomProfiles(WheelModel model)
{
    QSettings config;
    beginProfileGroup(config, model);
    QList<CustomProfile> profiles;
    for (const QString &key : config.childKeys()) {
        const QVariantList data = config.value(key).toList();
        if (data.size() != WheelFieldCount + 2 || data.at(0).toString().isEmpty())
            continue;
        CustomProfile profile;
        profile.name = data.at(0).toString();
        profile.gameId = data.at(1).toString();
        for (int i = 0; i < WheelFieldCount; ++i)
            profile.wheel.values[i] = data.at(i + 2).toInt();
        profiles.append(profile);
    }
    return profiles;
}

bool saveCustomProfile(WheelModel model, const CustomProfile &profile)
{
    QSettings config;
    beginProfileGroup(config, model);
    QVariantList data;
    data << profile.name << profile.gameId;
    for (int value : profile.wheel.values)
        data.append(value);
    config.setValue(profileKey(profile.name), data);
    config.sync();
    return config.status() == QSettings::NoError;
}

bool removeCustomProfile(WheelModel model, const QString &name)
{
    QSettings config;
    beginProfileGroup(config, model);
    config.remove(profileKey(name));
    config.sync();
    return config.status() == QSettings::NoError;
}
