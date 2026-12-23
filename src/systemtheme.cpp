/*
 * Tux Manager - Linux system monitor
 * Copyright (C) 2026 Petr Bena <petr@bena.rocks>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "systemtheme.h"
#include "colorscheme.h"
#include "logger.h"

#include <QApplication>
#include <QByteArray>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QIcon>
#include <QList>
#include <QPalette>
#include <QProcess>

// Qt follows GTK based desktops only through its gtk3 platform theme plugin, which is often not
// installed and is too heavy to bundle in the AppImage. Without it, Qt starts with a light palette
// and the Adwaita icon theme. This includes Qt 6.10, which does read the color scheme from the
// portal, but only after startup and without updating the application palette.

namespace
{
    constexpr int kQueryTimeoutMs = 1000;

    enum class Preference
    {
        None  = 0,
        Dark  = 1,
        Light = 2
    };

    //! Expects upper case content of XDG_CURRENT_DESKTOP, which can be a list such as UBUNTU:GNOME
    bool isGtkDesktop(const QByteArray &desktop)
    {
        // Same desktops for which Qt picks its gtk3 platform theme
        static const QList<QByteArray> gtk_desktops { "GNOME", "X-CINNAMON", "UNITY", "MATE", "XFCE", "LXDE" };
        for (const QByteArray &name : desktop.split(':'))
        {
            if (gtk_desktops.contains(name))
                return true;
        }
        return false;
    }

    //! Returns the color-scheme preference from the XDG desktop portal
    Preference readPortalPreference()
    {
        QDBusMessage call = QDBusMessage::createMethodCall("org.freedesktop.portal.Desktop",
                                                           "/org/freedesktop/portal/desktop",
                                                           "org.freedesktop.portal.Settings",
                                                           "Read");
        call << QString("org.freedesktop.appearance") << QString("color-scheme");
        const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, kQueryTimeoutMs);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
            return Preference::None;

        // Read() wraps the value in two variants
        QVariant value = reply.arguments().at(0);
        while (value.canConvert<QDBusVariant>())
            value = value.value<QDBusVariant>().variant();

        switch (value.toUInt())
        {
            case 1:
                return Preference::Dark;
            case 2:
                return Preference::Light;
            default:
                return Preference::None;
        }
    }

    //! Reads a key of the desktop's interface settings, returns an empty string when not available
    QString readInterfaceSetting(const QByteArray &desktop, const QString &key)
    {
        QString schema = "org.gnome.desktop.interface";
        if (desktop.contains("CINNAMON"))
            schema = "org.cinnamon.desktop.interface";
        else if (desktop.contains("MATE"))
            schema = "org.mate.interface";

        QProcess process;
        process.start("gsettings", QStringList() << "get" << schema << key);
        if (!process.waitForFinished(kQueryTimeoutMs) || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
            return QString();

        // Strings are printed quoted: 'Mint-Y-Dark'
        return QString::fromUtf8(process.readAllStandardOutput()).trimmed().remove('\'');
    }

    //! Same colors as the dark variant of Qt's Fusion palette
    QPalette darkPalette()
    {
        const QColor text(240, 240, 240);
        const QColor window(50, 50, 50);
        const QColor base = window.darker(140);
        const QColor mid = window.darker(130);
        const QColor dark = window.darker(150);
        const QColor shadow = dark.darker(135);
        const QColor highlight(48, 140, 198);
        const QColor disabled_text(130, 130, 130);
        QColor placeholder = text;
        placeholder.setAlpha(128);

        QPalette palette(text, window, window.lighter(150), dark, mid, text, base);
        palette.setColor(QPalette::Midlight, mid.lighter(110));
        palette.setColor(QPalette::Button, window);
        palette.setColor(QPalette::Shadow, shadow);
        palette.setColor(QPalette::Highlight, highlight);
        palette.setColor(QPalette::HighlightedText, text);
        palette.setColor(QPalette::Link, highlight);
        palette.setColor(QPalette::PlaceholderText, placeholder);

        palette.setColor(QPalette::Disabled, QPalette::Text, disabled_text);
        palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled_text);
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabled_text);
        palette.setColor(QPalette::Disabled, QPalette::Base, window);
        palette.setColor(QPalette::Disabled, QPalette::Shadow, shadow.lighter(150));
        palette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(145, 145, 145));
        return palette;
    }
}

void SystemTheme::Apply()
{
    // Other desktops either have their own Qt integration (Plasma, LXQt) or don't use these settings
    const QByteArray desktop = qgetenv("XDG_CURRENT_DESKTOP").toUpper();
    if (!isGtkDesktop(desktop))
        return;

    // Respect a platform theme picked by the user (e.g. qt6ct), except for gtk2 which is
    // set by the AppImage launcher and doesn't exist in Qt 6
    const QByteArray platform_theme = qgetenv("QT_QPA_PLATFORMTHEME");
    if (!platform_theme.isEmpty() && platform_theme != "gtk2")
        return;

    // Adwaita is what Qt hardcodes when it can't read the real icon theme
    if (QIcon::themeName() == "Adwaita")
    {
        const QString icon_theme = readInterfaceSetting(desktop, "icon-theme");
        if (!icon_theme.isEmpty())
            QIcon::setThemeName(icon_theme);
    }

    // Already dark, Qt was able to detect it
    if (ColorScheme::DetectDarkMode())
        return;

    Preference preference = readPortalPreference();
    if (preference == Preference::None && readInterfaceSetting(desktop, "gtk-theme").contains("dark", Qt::CaseInsensitive))
        preference = Preference::Dark;

    if (preference != Preference::Dark)
        return;

    LOG_DEBUG("SystemTheme: desktop uses a dark theme, applying dark palette");
    QApplication::setPalette(darkPalette());
}
