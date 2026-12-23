// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

Item {
    id: rule
    implicitHeight: 2

    // Keep the etched edge stable when the window loses focus.
    component Edge: Rectangle {
        id: edge
        required property color ink
        width: parent.width
        height: 1
        rotation: Qt.application.layoutDirection === Qt.RightToLeft ? 180 : 0
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.65; color: edge.ink }
            GradientStop { position: 1; color: Qt.alpha(edge.ink, 0) }
        }
    }

    Edge { ink: Qt.alpha(rule.palette.active.shadow, 0.25) }
    Edge {
        y: 1
        ink: Qt.alpha(rule.palette.active.light, 0.65)
    }
}
