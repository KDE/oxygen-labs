// SPDX-License-Identifier: GPL-2.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Item {
    id: root

    required property string label
    required property bool available
    required property bool active
    signal requested(bool turnOn)

    // Give the style the final paint bounds so it can draw the groove
    // and handle at the screen's device pixel ratio.
    QQC2.Switch {
        id: control
        anchors.fill: parent
        padding: 0
        contentItem: null
        indicator.width: control.width
        indicator.height: control.height
        Accessible.name: root.label
        enabled: root.available
        checked: root.active
        onToggled: {
            root.requested(checked);
            checked = Qt.binding(() => root.active);
        }
    }

    opacity: visible ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: Kirigami.Units.shortDuration } }
}
