// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bluezqt as BluezQt

QuickSwitch {
    label: i18n("Bluetooth power")
    available: BluezQt.Manager.rfkill.state !== BluezQt.Rfkill.Unknown
    active: BluezQt.Manager.bluetoothOperational
    onRequested: turnOn => {
        BluezQt.Manager.bluetoothBlocked = !turnOn;
        for (const adapter of BluezQt.Manager.adapters) {
            adapter.powered = turnOn;
        }
    }
}
