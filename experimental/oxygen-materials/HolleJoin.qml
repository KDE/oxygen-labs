import QtQuick

QtObject {
    required property real span
    required property real depth
    required property real gap
    required property real frame
    required property real radius
    required property real tip
    required property bool tight

    // As the cutout closes, the join follows the frame radius.
    readonly property real preferred: Math.min(radius, span / 2)
    readonly property real edgeRadius: Math.max(frame - depth, Math.min(preferred, frame + depth))

    // Once the straight segment disappears the join touches both circles.
    readonly property real offset: frame + tip - depth
    readonly property real tangentRadius: span > 0
        ? Math.min(frame, (span * span + offset * offset) / (2 * span) - tip)
        : frame

    readonly property real turn: Math.min(tight ? tangentRadius : edgeRadius, gap - frame)
    readonly property real arcRadius: Math.abs(turn)

    // Very narrow strips end partway around the frame corner.
    readonly property bool clipped: !tight && span < arcRadius
    readonly property bool touchesTip: tight && arcRadius + tip > 0
    readonly property real contactX: touchesTip ? span * arcRadius / (arcRadius + tip) : arcRadius
    readonly property real contactY: touchesTip ? (depth - frame + arcRadius) * tip / (arcRadius + tip) : 0
    readonly property point contact: clipped
        ? Qt.point(span, arcRadius - Math.sqrt(span * (2 * arcRadius - span)))
        : Qt.point(contactX, contactY)
}
