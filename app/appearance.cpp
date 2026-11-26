// SPDX-License-Identifier: GPL-3.0-only

#include "appearance.h"

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QHash>
#include <QPalette>

void applyAppearance(bool dark)
{
    struct Color {
        const char *token;
        const char *light;
        const char *dark;
    };
    const Color colors[] = {
        {"canvas",       "#edf2f7", "#101720"},
        {"surface",      "#ffffff", "#19232f"},
        {"field",        "#f7fafc", "#131d28"},
        {"text",         "#1b2a3c", "#edf4fb"},
        {"muted",        "#536579", "#adbed0"},
        {"border",       "#cdd8e5", "#354658"},
        {"hover",        "#eaf1f7", "#233344"},
        {"accent",       "#12668c", "#59c3eb"},
        {"accentHover",  "#0b5376", "#8bd6f3"},
        {"accentText",   "#ffffff", "#142833"},
        {"selection",    "#dcedf8", "#253e53"},
        {"selectedText", "#104d71", "#c5edff"},
        {"ready",        "#e0f1e8", "#233d39"},
        {"readyText",    "#175f48", "#9ce1c6"},
        {"warning",      "#fef2dc", "#3c3429"},
        {"warningText",  "#754610", "#f0ce93"},
    };

    QFile file(":/t150/appearance.qss");
    if (!file.open(QIODevice::ReadOnly))
        return;

    QPalette palette = qApp->palette();
    QHash<QString, QColor> values;
    QString style = QString::fromUtf8(file.readAll());
    style.replace("%mode%", dark ? "dark" : "light");
    for (const Color &color : colors) {
        const QString value = QLatin1String(dark ? color.dark : color.light);
        const QString name = QLatin1String(color.token);
        style.replace('%' + name + '%', value);
        values.insert(name, QColor(value));
    }

    palette.setColor(QPalette::Window, values.value("canvas"));
    palette.setColor(QPalette::WindowText, values.value("text"));
    palette.setColor(QPalette::Base, values.value("surface"));
    palette.setColor(QPalette::AlternateBase, values.value("field"));
    palette.setColor(QPalette::Text, values.value("text"));
    palette.setColor(QPalette::Button, values.value("field"));
    palette.setColor(QPalette::ButtonText, values.value("text"));
    palette.setColor(QPalette::Mid, values.value("border"));
    palette.setColor(QPalette::Highlight, values.value("selection"));
    palette.setColor(QPalette::HighlightedText, values.value("selectedText"));
    palette.setColor(QPalette::ToolTipBase, values.value("surface"));
    palette.setColor(QPalette::ToolTipText, values.value("text"));
    palette.setColor(QPalette::Link, values.value("accent"));
    palette.setColor(QPalette::LinkVisited, values.value("accent"));
    palette.setColor(QPalette::Disabled, QPalette::Text, values.value("muted"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, values.value("muted"));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, values.value("muted"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    palette.setColor(QPalette::PlaceholderText, values.value("muted"));
#endif
    qApp->setPalette(palette);
    qApp->setStyleSheet(style);
}
