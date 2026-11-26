// SPDX-License-Identifier: GPL-3.0-only

#include "settingswindow.h"

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QIcon>
#if QT_VERSION < QT_VERSION_CHECK(5, 0, 0)
#include <QTextCodec>
#endif

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
#if QT_VERSION < QT_VERSION_CHECK(5, 0, 0)
    QTextCodec::setCodecForTr(QTextCodec::codecForName("UTF-8"));
#endif
    app.setOrganizationName("t150-driver-x");
    app.setApplicationName("t150-control");
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
    app.setApplicationDisplayName(QCoreApplication::translate("SettingsWindow", "Thrustmaster Wheel Settings"));
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 7, 0)
    app.setDesktopFileName("t150-control");
#endif

    const bool startInTray = app.arguments().contains("--tray");
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString service = "org.t150driver.WheelSettings";
    const QString object = "/WheelSettings";
    const QDBusMessage show = QDBusMessage::createMethodCall(service, object, service, "showSettings");
    if (bus.isConnected() && !startInTray
        && bus.call(show, QDBus::Block, 1000).type() == QDBusMessage::ReplyMessage)
        return 0;

    QIcon icon;
    icon.addFile(":/t150/icons/24.png");
    icon.addFile(":/t150/icons/48.png");
    icon.addFile(":/t150/icons/128.png");
    app.setWindowIcon(icon);

    // Export the object before claiming the service name so it is ready from the first call.
    SettingsWindow window(icon, "/sys/bus/hid/drivers");
    if (bus.isConnected()
        && bus.registerObject(object, &window, QDBusConnection::ExportScriptableSlots)
        && !bus.registerService(service)) {
        if (!startInTray)
            bus.call(show, QDBus::NoBlock);
        return 0;
    }
    if (!startInTray)
        window.show();
    return app.exec();
}
