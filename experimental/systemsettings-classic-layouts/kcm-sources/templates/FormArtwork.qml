// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Effects
import org.kde.kirigami as Kirigami

// Keep the artwork outside the layout. Soften it where the form shares its corner.
Item {
    id: art
    required property FormMetrics metrics
    required property real freeHeight
    property bool useSideMargin: true
    readonly property real sideSpace: useSideMargin && !metrics.stacked
        ? width - metrics.inset - metrics.controlOffset - metrics.fieldSpace - metrics.columnGap : 0
    readonly property int size: Math.floor(Math.max(0, Math.min(256, width, height)))
    readonly property bool soften: size > Math.max(freeHeight, sideSpace)
    readonly property string iconName: typeof oxygenNavigation !== "undefined" && typeof kcm !== "undefined"
        ? oxygenNavigation.moduleIconName(kcm) : ""
    clip: true
    visible: size >= 96 && iconName.length > 0
    z: -0.5
    Kirigami.Icon {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: 256
        height: 256
        transformOrigin: Item.BottomRight
        scale: Math.max(0, art.size) / width
        opacity: art.soften ? 0.10 : 0.20
        layer.enabled: art.visible && art.soften && GraphicsInfo.api !== GraphicsInfo.Software
        layer.effect: MultiEffect {
            blurEnabled: true
            blurMax: 8
            blur: 0.5
        }
        source: art.visible ? art.iconName : ""
        animated: false
        Accessible.ignored: true
    }
}
