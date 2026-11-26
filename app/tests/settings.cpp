// SPDX-License-Identifier: GPL-3.0-only

#include "presets.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QTemporaryFile>

#include <iostream>
#include <stdexcept>

namespace {
void expect(bool result, const QString &message)
{
    if (!result)
        throw std::runtime_error(message.toStdString());
}

void removeTree(const QString &path)
{
    QDir directory(path);
    const QFileInfoList entries = directory.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        if (entry.isDir() && !entry.isSymLink())
            removeTree(entry.filePath());
        else
            QFile::remove(entry.filePath());
    }
    QDir().rmdir(path);
}

class TemporaryTree {
public:
    TemporaryTree()
    {
        expect(marker.open(), "Could not create a temporary file");
        path = marker.fileName() + ".d";
        expect(QDir().mkdir(path), "Could not create a temporary directory");
    }

    ~TemporaryTree() { removeTree(path); }

    QString path;

private:
    QTemporaryFile marker;
};

void writeSetting(const QString &path, const QByteArray &value)
{
    QFile file(path);
    const QByteArray line = value + '\n';
    expect(file.open(QIODevice::WriteOnly) && file.write(line) == line.size(), "Could not create " + path);
}

QByteArray readSetting(const QString &path)
{
    QFile file(path);
    expect(file.open(QIODevice::ReadOnly), "Could not read " + path);
    return file.readAll().trimmed();
}

QString createWheel(const QString &path, bool nativeDriver)
{
    expect(QDir().mkpath(path), "Could not create " + path);
    writeSetting(path + "/range", "540");
    writeSetting(path + "/gain", "40000");
    writeSetting(path + "/spring_level", "30");
    writeSetting(path + "/damper_level", "30");
    if (nativeDriver) {
        writeSetting(path + "/autocenter", "32768");
        writeSetting(path + "/enable_autocenter", "y");
    } else {
        writeSetting(path + "/friction_level", "30");
    }
    return path;
}

GamePreset preset(WheelModel model, const QString &id)
{
    QString error;
    const QList<GamePreset> games = loadGamePresets(model, error);
    expect(error.isEmpty(), error);
    expect(games.size() >= 86, QString("Incomplete %1 catalog").arg(wheelModelName(model)));
    QSet<QString> ids;
    for (const GamePreset &game : games) {
        expect(!ids.contains(game.id), "Duplicate game ID " + game.id);
        ids.insert(game.id);
    }
    for (const GamePreset &game : games) {
        if (game.id == id)
            return game;
    }
    throw std::runtime_error(QString("Missing preset %1").arg(id).toStdString());
}

QString guideValue(const GamePreset &game, const QString &section, const QString &setting)
{
    for (const GuideSection &group : game.guide) {
        if (group.name != section)
            continue;
        for (const QPair<QString, QString> &row : group.settings) {
            if (row.first == setting)
                return row.second;
        }
    }
    return QString();
}

void checkCatalogs()
{
    expect(preset(T150, "assetto-corsa").wheel[Rotation] == 1080, "Incorrect T150 rotation");
    expect(preset(TMX, "assetto-corsa").wheel[Rotation] == 900, "Incorrect TMX rotation");

    const GamePreset grid = preset(T300RS, "grid-2");
    expect(grid.wheel[Rotation] == 180 && grid.wheel[Gain] == 49151, "Incorrect T300RS GRID 2 preset");
    expect(grid.source.path().endsWith("-thrustmaster-tx-t300-settings/"), "Incorrect T300RS guide");

    const GamePreset acc = preset(T248, "assetto-corsa-competizione");
    expect(acc.wheel[Rotation] == 0 && acc.wheel[Gain] == 42598, "Incorrect T248 ACC preset");
    expect(guideValue(acc, "T248 on-wheel menu", "FFB") == "1", "Missing T248 on-wheel settings");
    expect(guideValue(acc, "GT4 steering angles", "Maserati") == QString::fromUtf8("900°"), "Missing per-car rotation");

    const GamePreset raceRoom = preset(T248, "raceroom-racing-experience");
    const QString feedback = QString::fromUtf8("Options → Control → Force Feedback");
    expect(guideValue(raceRoom, feedback, "Road Noise") == "65%", "Incorrect T248 RaceRoom guide");
    expect(guideValue(raceRoom, feedback, "Stationary Friction") == "100%", "Stale T248 RaceRoom guide");
}

void checkWheelWrites(const QString &root)
{
    const QString t150 = createWheel(root + "/hid-t150/0003:044F:B677.0001", true);
    const QString tmx = createWheel(root + "/hid-t150/0003:044F:B67F.0002", true);
    const QString t300 = createWheel(root + "/tmff2/0003:044F:B66E.0003", false);
    const QString t248 = createWheel(root + "/hid-tmff-new/0003:044F:B696.0004", false);
    createWheel(root + "/hid-generic/0003:044F:B696.0005", false);
    createWheel(root + "/tmff2/0003:044F:B669.0006", false);
    const QList<WheelDevice> wheels = WheelDevice::discover(root);
    expect(wheels.size() == WheelModelCount, "Discovery should ignore unrelated and generic HID devices");
    for (int i = 0; i < WheelModelCount; ++i)
        expect(wheels.at(i).model == i, "Discovered the wrong wheel model");

    QString error;
    expect(wheels.at(T300RS).apply(preset(T300RS, "grid-2").wheel, error), error);
    expect(readSetting(t300 + "/range") == "180", "T300RS range write failed");
    expect(readSetting(t300 + "/gain") == "49151", "T300RS gain write failed");
    expect(readSetting(t300 + "/spring_level") == "100", "T300RS spring write failed");
    expect(readSetting(t300 + "/damper_level") == "100", "T300RS damper write failed");
    expect(readSetting(t300 + "/friction_level") == "30", "Preset changed friction");

    const WheelSettings acc = preset(T248, "assetto-corsa-competizione").wheel;
    expect(wheels.at(T248).apply(acc, error), error);
    expect(readSetting(t248 + "/range") == "540", "Per-car preset overwrote the current angle");
    expect(readSetting(t248 + "/gain") == "42598", "T248 gain write failed");
    expect(!QFile::exists(t248 + "/autocenter"), "Preset wrote to a control that the driver lacks");

    writeSetting(t248 + "/range", "1080");
    WheelSettings invalid = acc;
    invalid[Rotation] = 901;
    invalid[Gain] = 0;
    expect(!wheels.at(T248).apply(invalid, error), "Accepted a rotation above the T248 limit");
    expect(readSetting(t248 + "/gain") == "42598", "Invalid preset partially changed wheel settings");
    expect(wheels.at(T248).apply(preset(T248, "assetto-corsa").wheel, error), error);
    expect(readSetting(t248 + "/range") == "900", "Shared tmff2 range prevented a T248 update");

    expect(wheels.at(TMX).apply(preset(TMX, "assetto-corsa").wheel, error), error);
    expect(readSetting(tmx + "/range") == "900", "TMX range write failed");
    expect(readSetting(tmx + "/enable_autocenter") == "0", "TMX centering mode write failed");
    expect(readSetting(t150 + "/range") == "540", "Applying a preset changed an unselected wheel");
}

void checkProfiles(const QString &root)
{
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, root);
    const CustomProfile profile = {"My profile", "grid-2", preset(T300RS, "grid-2").wheel};
    expect(saveCustomProfile(T300RS, profile), "Could not save a T300RS profile");
    expect(loadCustomProfiles(T248).isEmpty(), "T300RS profile appeared on the T248");
    expect(saveCustomProfile(T150, profile), "Could not save a T150 profile");
    expect(loadCustomProfiles(TMX).size() == 1, "T150 and TMX should share the existing profile group");
    expect(removeCustomProfile(T300RS, profile.name), "Could not delete a T300RS profile");
    expect(loadCustomProfiles(T150).size() == 1, "Deleting a T300RS profile affected the T150");
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setOrganizationName("t150-control-test");
    app.setApplicationName("settings");
    try {
        const TemporaryTree tree;
        checkCatalogs();
        checkWheelWrites(tree.path + "/drivers");
        checkProfiles(tree.path + "/config");
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
