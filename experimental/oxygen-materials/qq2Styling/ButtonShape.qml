import QtQuick
import QtQuick.Shapes

Shape {
    id: buttonShape

    required property real cornerRadius
    property int marginValue: 0
    property color fillColor
    property var fillGradient: null
    property var bodyLayer
    property int deformation: 3

    property real mouseX: width * 0.5
    property bool isPressed: false

    anchors.margins: marginValue
    preferredRendererType: Shape.CurveRenderer



    QtObject {
        id: areaM
        property real mouseX: buttonShape.mouseX
        property bool pressed: buttonShape.isPressed
    }

    property real radius: Math.min(cornerRadius, height / 2)
    readonly property real clampedMouseX: Math.max(radius + 22, Math.min(width - radius - 22, areaM.mouseX))
    readonly property real clampedMouseXmin: Math.max(radius + 2, Math.min(width - radius - 2, areaM.mouseX))

    property real deltaYCenter: areaM.pressed ? deformation : 0
    property real deltaLeft: areaM.pressed ? deformation * 1.4 * Math.pow((width - clampedMouseXmin) / width, 2) : 0
    property real deltaRight: areaM.pressed ? deformation * 1.4 * Math.pow(clampedMouseXmin / width, 2) : 0

    Behavior on deltaYCenter {
        NumberAnimation{
            easing.period: 0.42
            easing.amplitude: 1.3
            duration: 1300
            easing.overshoot: 5
            easing.type: Easing.OutElastic
        }
    }
    Behavior on deltaLeft {
        NumberAnimation {
            duration: 1250
            easing.overshoot: 5
            easing.type: Easing.OutElastic
        }
    }
    Behavior on deltaRight {
        NumberAnimation {
            duration: 1250
            easing.overshoot: 5
            easing.type: Easing.OutElastic
        }
    }

    property var points: {
        // Leave room between the edges during the elastic overshoot.
        const l = Math.min(deltaLeft, height * 0.45)
        const r = Math.min(deltaRight, height * 0.45)
        const c = Math.min(deltaYCenter, height * 0.45)
        // Keep the short PathCurve segment from folding back near the corner.
        const margin = Math.min(width / 2, radius + (width - 2 * radius) * 0.24)
        const x = Math.max(margin, Math.min(clampedMouseX, width - margin))

        // Meet the long edge tangentially at the end of each arc.
        function contact(distance, inset, arc) {
            const dx = distance - arc
            const dy = c - inset - arc
            const length = Math.hypot(dx, dy)
            if (arc <= 0 || length <= arc)
                return Qt.point(arc, inset)
            const angle = Math.atan2(dy, dx) + Math.asin(arc / length)
            return Qt.point(arc * (1 + Math.sin(angle)),
                            inset + arc * (1 - Math.cos(angle)))
        }

        const left = contact(x, l, leftArcRadius)
        const right = contact(width - x, r, rightArcRadius)
        return [
            left,
            Qt.point(x, c),
            Qt.point(width - right.x, right.y),
            Qt.point(width, r + rightArcRadius),
            Qt.point(width, height - (r + rightArcRadius)),
            Qt.point(width - right.x, height - right.y),
            Qt.point(x, height - c),
            Qt.point(left.x, height - left.y),
            Qt.point(0, height - (l + leftArcRadius)),
            Qt.point(0, l + leftArcRadius)
        ]
    }

    readonly property real leftArcRadius: Math.min(radius, width / 2,
            Math.max(height * 0.05, height / 2 - deltaLeft))
    readonly property real rightArcRadius: Math.min(radius, width / 2,
            Math.max(height * 0.05, height / 2 - deltaRight))

    ShapePath {
        strokeColor: "transparent"
        fillColor: buttonShape.fillColor
        fillGradient: buttonShape.fillGradient

        startX: buttonShape.points[0].x
        startY: buttonShape.points[0].y

        PathCurve {
            x: buttonShape.points[1].x
            y: buttonShape.points[1].y
        }
        PathCurve {
            x: buttonShape.points[2].x
            y: buttonShape.points[2].y
        }
        PathArc {
            x: buttonShape.points[3].x
            y: buttonShape.points[3].y
            radiusX: buttonShape.rightArcRadius
            radiusY: buttonShape.rightArcRadius
        }
        PathLine {
            x: buttonShape.points[4].x
            y: buttonShape.points[4].y
        }
        PathArc {
            x: buttonShape.points[5].x
            y: buttonShape.points[5].y
            radiusX: buttonShape.rightArcRadius
            radiusY: buttonShape.rightArcRadius
        }
        PathCurve {
            x: buttonShape.points[6].x
            y: buttonShape.points[6].y
        }
        PathCurve {
            x: buttonShape.points[7].x
            y: buttonShape.points[7].y
        }
        PathArc {
            x: buttonShape.points[8].x
            y: buttonShape.points[8].y
            radiusX: buttonShape.leftArcRadius
            radiusY: buttonShape.leftArcRadius
        }
        PathLine {
            x: buttonShape.points[9].x
            y: buttonShape.points[9].y
        }
        PathArc {
            x: buttonShape.points[0].x
            y: buttonShape.points[0].y
            radiusX: buttonShape.leftArcRadius
            radiusY: buttonShape.leftArcRadius
        }
    }
}
