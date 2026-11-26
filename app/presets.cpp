#include "presets.h"

#include "../common/t150_presets.h"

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

GamePreset readGame(QXmlStreamReader &xml)
{
    GamePreset game;
    game.id = xml.attributes().value("id").toString();
    game.name = xml.attributes().value("name").toString();
    game.source = QUrl(QString("https://www.briankoponen.com/%1-thrustmaster-tmx-t150-settings/").arg(game.id));
    game.wheel = defaultWheelSettings();
    game.tmxRotation = 0;
    while (xml.readNextStartElement()) {
        if (xml.name() == QLatin1String("wheel")) {
            game.wheel[Rotation] = attribute(xml, "rotation", 1, 1080);
            game.tmxRotation = xml.attributes().hasAttribute("tmx-rotation")
                ? attribute(xml, "tmx-rotation", 1, 900) : game.wheel[Rotation];
            const int gain = attribute(xml, "gain", 0, 100);
            game.wheel[Gain] = T150_GAIN_PCT(gain);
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
    if (!xml.hasError() && (game.id.isEmpty() || game.name.isEmpty() || !game.tmxRotation || game.guide.isEmpty()))
        xml.raiseError(QString("Incomplete game preset %1.").arg(game.id));
    return game;
}

QString profileKey(const QString &name)
{
    return QString::fromLatin1(name.toCaseFolded().toUtf8().toHex());
}
}

QList<GamePreset> loadGamePresets(QString &error)
{
    QFile file(":/t150/game-presets.xml");
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return QList<GamePreset>();
    }
    QXmlStreamReader xml(&file);
    QList<GamePreset> games;
    if (xml.readNextStartElement() && xml.name() == QLatin1String("presets")) {
        while (xml.readNextStartElement()) {
            if (xml.name() == QLatin1String("game"))
                games.append(readGame(xml));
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

QList<CustomProfile> loadCustomProfiles()
{
    QSettings config;
    config.beginGroup("profiles");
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

bool saveCustomProfile(const CustomProfile &profile)
{
    QSettings config;
    config.beginGroup("profiles");
    QVariantList data;
    data << profile.name << profile.gameId;
    for (int value : profile.wheel.values)
        data.append(value);
    config.setValue(profileKey(profile.name), data);
    config.sync();
    return config.status() == QSettings::NoError;
}

bool removeCustomProfile(const QString &name)
{
    QSettings config;
    config.beginGroup("profiles");
    config.remove(profileKey(name));
    config.sync();
    return config.status() == QSettings::NoError;
}
