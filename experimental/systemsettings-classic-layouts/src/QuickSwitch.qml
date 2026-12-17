// SPDX-License-Identifier: GPL-2.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2

Item {
    id: root

    required property string label
    required property bool available
    required property bool active
    property bool tileHovered: false
    signal requested(bool turnOn)

    // Keep the native switch at its final size, even while showing the dot.
    HoverHandler { id: pointer }
    Rectangle {
        anchors.centerIn: parent
        width: 10
        border.width: 1
        border.color: control.palette.base
        height: width
        radius: width / 2
        antialiasing: true
        visible: !control.visible
        color: root.active && root.available ? control.palette.highlight : control.palette.mid
    }

    // Give the style the final paint bounds so it can draw the groove
    // and handle at the screen's device pixel ratio.
    QQC2.Switch {
        id: control
        anchors.fill: parent
        visible: root.enabled && (root.tileHovered || pointer.hovered || visualFocus)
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
}
