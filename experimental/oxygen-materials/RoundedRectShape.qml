import QtQuick
import QtQuick.Shapes

Shape {
    id: root

    property real r: 16
    property real bottomLeftRadius: r
    required property real topGap
    required property real rightGap
    
    property color strokeColor: "white"
    property real strokeWidth: 1
    property color fillColor: "#56ffffff"
    property var fillGradient: null

    width: 344
    height: 455

    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        id: path

        readonly property real frame: Math.max(0, root.bottomLeftRadius)
        readonly property real radius: Math.max(0, root.r)
        readonly property real preferred: Math.min(radius, root.width / 2, root.height / 2)

        // Keep the tip tangent to the top and right sides of the cutout.
        // Only the shared top-right window corner forces it to the frame radius.
        readonly property real farGap: Math.max(root.topGap, root.rightGap)
        readonly property real room: Math.max(0, Math.min(root.width + root.topGap, root.height + root.rightGap) - frame)
        readonly property real tip: Math.min(room, Math.max(frame - farGap, Math.min(preferred, frame + farGap)))

        // As an edge approaches the corner, grow the opposite join to meet
        // the frame tangentially. At zero extent that join is the frame arc.
        readonly property bool tight: root.width + root.height < frame + tip

        readonly property HolleJoin left: HolleJoin {
            span: root.width
            depth: root.height
            gap: root.topGap
            frame: path.frame
            radius: path.radius
            tip: path.tip
            tight: path.tight
        }

        readonly property HolleJoin bottom: HolleJoin {
            span: root.height
            depth: root.width
            gap: root.rightGap
            frame: path.frame
            radius: path.radius
            tip: path.tip
            tight: path.tight
        }

        strokeColor: root.strokeColor
        strokeWidth: root.strokeWidth
        fillColor: root.fillGradient ? "transparent" : root.fillColor
        fillGradient: root.fillGradient

        startX: 0
        startY: tight ? root.height - frame : -left.turn

        PathArc {
            x: path.left.contact.x
            y: path.left.contact.y
            radiusX: path.left.arcRadius
            radiusY: radiusX
            direction: path.left.turn < 0 ? PathArc.Clockwise : PathArc.Counterclockwise
        }
        PathLine {
            x: path.tight ? path.left.contact.x : root.width - path.bottom.contact.y - path.tip
            y: path.left.contact.y
        }
        PathArc {
            x: root.width - path.bottom.contact.y
            y: path.tight ? root.height - path.bottom.contact.x : path.left.contact.y + path.tip
            radiusX: path.tip
            direction: PathArc.Clockwise
            radiusY: radiusX
        }
        PathLine {
            x: root.width - path.bottom.contact.y
            y: root.height - path.bottom.contact.x
        }
        PathArc {
            x: path.tight ? path.frame : root.width + path.bottom.turn
            y: root.height
            radiusX: path.bottom.arcRadius
            radiusY: radiusX
            direction: path.bottom.turn < 0 ? PathArc.Clockwise : PathArc.Counterclockwise
        }
        PathLine { x: path.frame; y: root.height }
        PathArc { x: 0; y: root.height - path.frame; radiusX: path.frame; radiusY: radiusX }
        PathLine { x: path.startX; y: path.startY }
    }
}
