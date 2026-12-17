// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.plasma.private.volume as Audio

QuickSwitch {
    readonly property var output: Audio.PreferredDevice.sink
    label: i18n("Default sound output")
    available: !!output && output.name !== "auto_null"
    active: available && !output.muted
    onRequested: turnOn => {
        if (available) {
            output.muted = !turnOn;
        }
    }
}
