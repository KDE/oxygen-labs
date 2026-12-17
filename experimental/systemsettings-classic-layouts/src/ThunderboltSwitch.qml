// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.plasma.workspace.dbus as DBus

QuickSwitch {
    label: i18n("Thunderbolt device authorization")
    available: manager.properties.AuthMode === "enabled" || manager.properties.AuthMode === "disabled"
    active: manager.properties.AuthMode === "enabled"
    onRequested: turnOn => {
        manager.properties.AuthMode = turnOn ? "enabled" : "disabled";
    }

    DBus.Properties {
        id: manager
        busType: DBus.BusType.System
        service: "org.freedesktop.bolt"
        path: "/org/freedesktop/bolt"
        iface: "org.freedesktop.bolt1.Manager"
    }
}
