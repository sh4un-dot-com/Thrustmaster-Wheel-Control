// SPDX-License-Identifier: GPL-3.0-only

#include "wheel.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {
struct WheelSpec {
    const char *name;
    const char *driverDirectory;
    const char *const ids[3];
    int minimumRotation;
    int maximumRotation;
    bool hardwareCentering;
};

// Match the USB identities and range setters of hid-t150 and hid-tmff2.
const WheelSpec wheelSpecs[WheelModelCount] = {
    {"T150",   "hid-t150", {"B677", 0, 0},          270, 1080, true},
    {"TMX",    "hid-t150", {"B67F", 0, 0},          270,  900, true},
    {"T300RS", "tmff2",    {"B66D", "B66E", "B66F"},  40, 1080, false},
    {"T248",   "tmff2",    {"B696", 0, 0},          140,  900, false},
};

const char *const attributes[] = {
    "range", "gain", "autocenter", "enable_autocenter", "spring_level", "damper_level"
};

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

const char *wheelModelName(WheelModel model)
{
    return wheelSpecs[model].name;
}

int minimumRotation(WheelModel model)
{
    return wheelSpecs[model].minimumRotation;
}

int maximumRotation(WheelModel model)
{
    return wheelSpecs[model].maximumRotation;
}

bool hasHardwareCentering(WheelModel model)
{
    return wheelSpecs[model].hardwareCentering;
}

WheelSettings defaultWheelSettings(WheelModel model)
{
    if (hasHardwareCentering(model))
        return WheelSettings{{maximumRotation(model), 65535, forceFromPercent(50), 0, 100, 100}};
    return WheelSettings{{900, 40000, 0, 0, 30, 30}};
}

int forceFromPercent(int percent)
{
    return qRound(percent * 65535.0 / 100);
}

QString WheelDevice::id() const
{
    return QFileInfo(path).fileName();
}

QList<WheelDevice> WheelDevice::discover(const QString &driversDirectory)
{
    QList<WheelDevice> devices;
    for (int i = 0; i < WheelModelCount; ++i) {
        const WheelModel model = static_cast<WheelModel>(i);
        const WheelSpec &spec = wheelSpecs[model];
        QStringList driverNames = QStringList() << spec.driverDirectory;
        if (!spec.hardwareCentering)
            driverNames.append("hid-tmff-new");
        QStringList filters;
        for (const char *id : spec.ids) {
            if (id)
                filters.append(QString("0003:044F:%1.*").arg(QLatin1String(id)));
        }
        for (const QString &driverName : driverNames) {
            const QDir driver(QDir(driversDirectory).filePath(driverName));
            for (const QString &id : driver.entryList(filters, QDir::Dirs, QDir::Name)) {
                const QString path = driver.filePath(id);
                if (!QFileInfo(path + "/range").exists())
                    continue;
                int range = spec.maximumRotation;
                int reported = 0;
                if (readValue(path + "/max_range", reported) && reported >= spec.minimumRotation)
                    range = qMin(range, reported);
                devices.append(WheelDevice{path, model, range});
            }
        }
    }
    return devices;
}

bool WheelDevice::read(WheelSettings &settings, QString &error) const
{
    const bool hardwareCentering = hasHardwareCentering(model);
    WheelSettings current = defaultWheelSettings(model);
    // hid-tmff2 versions with module-wide range readback can report the
    // last range applied to a different wheel on the same driver.
    const int reportedMinimum = hardwareCentering ? minimumRotation(model) : minimumRotation(T300RS);
    const int reportedMaximum = hardwareCentering ? maxRotation : maximumRotation(T300RS);
    for (int i = 0; i < WheelFieldCount; ++i) {
        if (!hardwareCentering && (i == AutoCenter || i == HardwareCenter))
            continue;
        const QString attribute = attributes[i];
        const int lower = i == Rotation ? reportedMinimum : 0;
        const int upper = i == Rotation ? reportedMaximum : maximum[i];
        int value = 0;
        if (!readValue(path + '/' + attribute, value) || value < lower || value > upper) {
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
    const bool hardwareCentering = hasHardwareCentering(model);
    QList<WheelField> order;
    if (hardwareCentering && !settings[HardwareCenter])
        order.append(HardwareCenter);
    if (settings[Rotation] != 0 || hardwareCentering)
        order.append(Rotation);
    order.append(Gain);
    if (hardwareCentering)
        order.append(AutoCenter);
    order << Spring << Damper;
    if (hardwareCentering && settings[HardwareCenter])
        order.append(HardwareCenter);

    QList<WheelField> changed;
    for (WheelField field : order) {
        const int upper = field == Rotation ? maxRotation : maximum[field];
        const int lower = field == Rotation ? minimumRotation(model) : 0;
        const QString attribute = attributes[field];
        if (settings[field] < lower || settings[field] > upper) {
            error = message("The %1 value is outside this wheel's supported range.").arg(attribute);
            return false;
        }
        // Range and gain may be shared in sysfs, while their setters target
        // only this device. Send both when applying a tmff2 preset.
        if (settings[field] == before[field] && (hardwareCentering || (field != Rotation && field != Gain)))
            continue;
        if (!QFileInfo(path + '/' + attribute).isWritable()) {
            error = message("Cannot write %1. Check the %2 wheel permissions and reconnect it.")
                        .arg(attribute, hardwareCentering ? "hid-t150" : "hid-tmff2");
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
            int original = before[written];
            if (written == Rotation)
                original = qBound(minimumRotation(model), original, maxRotation);
            if (!writeValue(path + '/' + attributes[written], original, restoreError) || original != before[written])
                restored = false;
        }
        if (!restored)
            error += ' ' + message("The previous settings could not be fully restored. Read the wheel to check its values.");
        return false;
    }
    return true;
}
