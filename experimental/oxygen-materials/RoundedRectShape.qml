import QtQuick
import QtQuick.Shapes

Shape {
    id: root

    readonly property real l: width
    readonly property  real h: height
    property real r: 16
    
    property color strokeColor: "white"
    property real strokeWidth: 1
    property color fillColor: "#56ffffff"
    property var fillGradient: null

    width: 344
    height: 455

    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        id: path

        readonly property real _r: Math.max(0, root.r)
        
        strokeColor: root.strokeColor
        strokeWidth: root.strokeWidth
        fillColor: root.fillGradient ? "transparent" : root.fillColor
        fillGradient: root.fillGradient
        
        startX: 0; startY: - Math.min(path._r, root.l / 2)
        PathArc { x: radiusX; y: 0; radiusX: Math.min(path._r, root.l / 2); radiusY: radiusX; direction: PathArc.Counterclockwise }
        PathLine { x: root.l - Math.min(path._r, root.l / 2, root.h / 2 ); y: 0 }
        PathArc { x: root.l; y: radiusX; radiusX: Math.min(path._r, root.l / 2, root.h / 2); radiusY:radiusX }
        PathLine { x: root.l; y: root.h - Math.min(path._r, root.h / 2) }
        PathArc { x: root.l + radiusX; y: root.h; radiusX: Math.min(path._r, root.h / 2); radiusY: radiusX; direction: PathArc.Counterclockwise }
        PathLine { x: path._r; y: root.h }
        PathArc { x: 0; y: root.h - path._r ; radiusX: path._r; radiusY: path._r }
        PathLine { x: 0; y: -path._r }
    }
}

