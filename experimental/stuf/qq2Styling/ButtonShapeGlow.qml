import QtQuick
import QtQuick.Shapes
import QtQuick.Effects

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

    property real radius: Math.min(cornerRadius, height / 2)
    readonly property real clampedMouseX: Math.max(radius + 22, Math.min(width - radius - 22, mouseX))
    readonly property real clampedMouseXmin: Math.max(radius + 2, Math.min(width - radius - 2, mouseX))

    property real deltaYCenter: isPressed ? deformation : 0
    property real deltaLeft: isPressed? deformation * 1.4 * Math.pow((width - clampedMouseXmin) / width, 2) : 0
    property real deltaRight: isPressed ? deformation * 1.4 * Math.pow(clampedMouseXmin / width, 2) : 0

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

    property var points: [
        Qt.point(radius - deltaLeft, deltaLeft),
        Qt.point(clampedMouseX, deltaYCenter),
        Qt.point(width - radius + deltaRight, deltaRight),
        Qt.point(width, radius),
        Qt.point(width, height - radius),
        Qt.point(width - radius + deltaRight, height - deltaRight),
        Qt.point(clampedMouseX, height - deltaYCenter),
        Qt.point(radius - deltaLeft, height - deltaLeft),
        Qt.point(0, height - radius),
        Qt.point(0, radius)
    ]

    readonly property real leftArcRadius: Math.max(0, radius - deltaLeft)
    readonly property real rightArcRadius: Math.max(0, radius - deltaRight)

    ShapePath {
        strokeWidth: 0


        fillColor: "#df8aff"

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