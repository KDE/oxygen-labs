// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.plasma.networkmanagement as PlasmaNM
import org.kde.plasma.workspace.dbus as DBus

QuickSwitch {
    label: i18n("Networking (Wi-Fi and wired connections)")
    available: service.registered
    active: connections.networkingEnabled
    onRequested: turnOn => handler.enableNetworking(turnOn)

    PlasmaNM.EnabledConnections { id: connections }
    PlasmaNM.Handler { id: handler }
    DBus.DBusServiceWatcher {
        id: service
        busType: DBus.BusType.System
        watchedService: "org.freedesktop.NetworkManager"
    }
}
