import QtQuick

ShaderEffect {
    id: pearl

    required property MaterialWindow panel
    property real textureScale: 3.0
    property real motionStrength: 1.0
    property real motionSparkleStrength: 1.0
    property real lightRadius: 265
    property real hoverStrength: 0.5
    property real sparkleDensity: 0.032
    property real sparkleStrength: 1.8
    property int sparkleDuration: 9000

    HoverHandler {
        id: pointer
        parent: pearl.panel
        blocking: false
    }

    readonly property vector2d lightPosition: Qt.vector2d(pointer.point.position.x, pointer.point.position.y)
    // Request a frame even when only the hidden texture layer changes.
    onLightPositionChanged: panel.Window.window?.update()
    property real lightIntensity: pointer.hovered ? hoverStrength : 0
    Behavior on lightIntensity {
        NumberAnimation { duration: 140; easing.type: Easing.OutQuad }
    }

    // The distance from a delayed copy of the position grows with drag speed.
    property point trailingPosition: Qt.point(panel.x, panel.y)
    Behavior on trailingPosition {
        PropertyAnimation { duration: 280; easing.type: Easing.OutQuad }
    }
    readonly property real motionSparkle: Math.min(1, Math.max(0, motionSparkleStrength)
        * Math.hypot(panel.x - trailingPosition.x, panel.y - trailingPosition.y) * panel.style.globalScale / 60)

    property real shimmerPhase: 0
    NumberAnimation on shimmerPhase {
        running: pearl.panel.visible && pearl.panel.textureOpacity > 0
            && pearl.panel.Window.visibility !== Window.Minimized
            && (pointer.hovered || (pearl.sparkleDensity > 0 && pearl.sparkleStrength > 0))
        from: 0
        to: 12 * 2 * Math.PI
        duration: 12 * pearl.sparkleDuration
        loops: Animation.Infinite
    }

    // Only the reflection moves. The nacre layers stay in panel coordinates.
    readonly property vector2d panelSize: Qt.vector2d(width, height)
    readonly property vector2d tilt: Qt.vector2d(
        motionStrength * ((panel.x + width / 2) / Math.max(1, panel.parent.width) - 0.5),
        motionStrength * ((panel.y + height / 2) / Math.max(1, panel.parent.height) - 0.5))
    fragmentShader: "motherofpearl.frag.qsb"
}
