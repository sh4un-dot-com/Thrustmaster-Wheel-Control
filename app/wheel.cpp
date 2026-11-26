#include "wheel.h"

#include "../common/t150_presets.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {
const char *const attributes[] = {
    "range", "gain", "autocenter", "enable_autocenter", "spring_level", "damper_level"
};

const int minimum[] = {T150_RANGE_MIN, 0, 0, 0, 0, 0};
const int maximum[] = {1080, 65535, 65535, 1, 100, 100};

QString message(const char *source)
{
    return QCoreApplication::translate("WheelDevice", source);
}

bool readValue(const QString &path, int &value)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray bytes = file.read(128).trimmed();
    if (bytes == "y" || bytes == "n") {
        value = bytes == "y";
        return true;
    }
    bool ok = false;
    value = bytes.toInt(&ok);
    return ok;
}

bool writeValue(const QString &path, int value, QString &error)
{
    QFile file(path);
    const QByteArray bytes = QByteArray::number(value) + '\n';
    if (file.open(QIODevice::WriteOnly | QIODevice::Unbuffered)
        && file.write(bytes) == bytes.size())
        return true;
    error = message("Could not write %1. %2").arg(QFileInfo(path).fileName(), file.errorString());
    return false;
}
}

WheelSettings defaultWheelSettings()
{
    const t150_preset &preset = *T150_PRESET_DEFAULT;
    const WheelSettings settings = {{preset.range_deg, preset.gain, preset.autocenter,
                                     preset.enable_autocenter, preset.spring_level, preset.damper_level}};
    return settings;
}

int minimumRotation()
{
    return T150_RANGE_MIN;
}

QString WheelDevice::id() const
{
    return QFileInfo(path).fileName();
}

QList<WheelDevice> WheelDevice::discover(const QString &driverDirectory)
{
    const QDir driver(driverDirectory);
    const QStringList names = driver.entryList(QStringList() << "0003:044F:B677.*" << "0003:044F:B67F.*",
                                               QDir::Dirs, QDir::Name);
    QList<WheelDevice> devices;
    for (const QString &id : names) {
        const QString path = driver.filePath(id);
        if (!QFileInfo(path + "/range").exists())
            continue;
        const bool isTmx = id.startsWith("0003:044F:B67F.");
        const int limit = isTmx ? 900 : 1080;
        int range = 0;
        if (!readValue(path + "/max_range", range) || range < T150_RANGE_MIN || range > limit)
            range = limit;
        const WheelDevice wheel = {path, isTmx ? QString("TMX") : QString("T150"), range};
        devices.append(wheel);
    }
    return devices;
}

bool WheelDevice::read(WheelSettings &settings, QString &error) const
{
    WheelSettings current;
    for (int i = 0; i < WheelFieldCount; ++i) {
        const QString attribute = attributes[i];
        const int upper = i == Rotation ? maxRotation : maximum[i];
        int value = 0;
        if (!readValue(path + '/' + attribute, value) || value < minimum[i] || value > upper) {
            error = message("Could not read a valid %1 value from the wheel.").arg(attribute);
            return false;
        }
        current.values[i] = value;
    }
    settings = current;
    return true;
}

bool WheelDevice::apply(const WheelSettings &settings, QString &error) const
{
    WheelSettings before;
    if (!read(before, error))
        return false;

    // When switching to game centering, release hardware centering first.
    // When enabling hardware centering, set its strength before enabling it.
    QList<WheelField> order;
    if (!settings[HardwareCenter])
        order.append(HardwareCenter);
    order << Rotation << Gain << AutoCenter << Spring << Damper;
    if (settings[HardwareCenter])
        order.append(HardwareCenter);

    QList<WheelField> changed;
    for (WheelField field : order) {
        const int upper = field == Rotation ? maxRotation : maximum[field];
        const QString attribute = attributes[field];
        if (settings[field] < minimum[field] || settings[field] > upper) {
            error = message("The %1 value is outside this wheel's supported range.").arg(attribute);
            return false;
        }
        if (settings[field] == before[field])
            continue;
        if (!QFileInfo(path + '/' + attribute).isWritable()) {
            error = message("Cannot write %1. Check that the hid-t150 udev rules are installed and reconnect the wheel.")
                        .arg(attribute);
            return false;
        }
        changed.append(field);
    }

    QList<WheelField> attempted;
    for (WheelField field : changed) {
        const QString attributePath = path + '/' + attributes[field];
        attempted.prepend(field);
        if (writeValue(attributePath, settings[field], error))
            continue;

        int observed = 0;
        if (readValue(attributePath, observed) && observed == before[field])
            attempted.removeFirst();
        bool restored = true;
        for (WheelField written : attempted) {
            QString restoreError;
            if (!writeValue(path + '/' + attributes[written], before[written], restoreError))
                restored = false;
        }
        if (!restored)
            error += ' ' + message("The previous settings could not be fully restored. Read the wheel to check its values.");
        return false;
    }
    return true;
}
