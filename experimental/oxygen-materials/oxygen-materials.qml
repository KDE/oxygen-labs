import QtQuick
import QtQuick.Controls
import QtQuick.Shapes
import "qq2Styling"


Window {
    width: 1920
    height: 1080
    visible: true
    title: qsTr("Style")
    flags: Qt.FramelessWindowHint

    QtObject {
        id: style
        property color backgroundColor: "#191716"
        property color textColor: "#e0e0e0"
        property color textColorLight: "#35251b"
        property color textColorDark: "#e0e0e0"
        property color textOutlineColorLight: "#faf5f3"
        property color textOutlineColorDark: "#101010"
        property color accentColor: "#3daee9"
        property color buttonColorLight: "#eae0dd"
        property color buttonColorDark: "#2c1f19"
        property color outlineColorLight: "#f5f0ee"
        property color outlineColorDark: "#684e44"
        property color dropShadowColorLight: "#90000000"
        property color dropShadowColorDark: "#000000"
        property int cornerRadius: 26
        property int padding: 8
        property real textureOpacity: 0.06
        property real globalScale: 1.0
        property real globalVolume: 1.0
    }

    Item {
        id: sceneContent
        anchors.fill: parent

        Image {
            id: background

            source: "./images/image1.png"
        }

        Item {
            id: scaledContent

            anchors.fill: parent
            transform: Scale {
                xScale: style.globalScale
                yScale: style.globalScale
                origin.x: scaledContent.width / 2
                origin.y: scaledContent.height / 2
            }

            Item {
                id: referenceContainer

                x: 900
                y: 340
                width: 900
                height: 490

                BorderImage {
                    id: reference

                    source: "./images/darkWindow.png"
                    anchors.fill: parent
                    anchors.topMargin: -48+2
                    anchors.leftMargin: -53+3
                    anchors.rightMargin: -53+3
                    anchors.bottomMargin: -55+2
                    border.left: 65
                    border.right: 65
                    border.top: 60
                    border.bottom: 67
                    horizontalTileMode: BorderImage.Stretch
                    verticalTileMode: BorderImage.Stretch
                }
                DragResizable {
                    target: referenceContainer
                    anchors.fill: target
                }
            }

        } // end scaledContent
    } // end sceneContent

    Item {
        id: windowRectScaled
        anchors.fill: parent
        transform: Scale {
            xScale: style.globalScale
            yScale: style.globalScale
            origin.x: windowRectScaled.width
            origin.y: windowRectScaled.height
        }

        WindowRect {
            x: 400
            y: 340
            style: style
            sceneContent: sceneContent
            backgroundItem: background
            blurOpacity: blurOpacitySlider.value
            holleShadowColor: style.dropShadowColorDark
            mouseGlowColor: "#eae0dd"
            mouseGlowEnabled: true

            Row {
                z: 345
                x: parent.width - width - Math.max(20, style.cornerRadius/1.3) + height/2
                y: 20 - height/2
                spacing: 12

                CollapseButton { style: style; width: 19; height: 19; deformation: 0
                    textColor: style.textColorDark
                    outlineColor: style.outlineColorDark
                    buttonColor: style.buttonColorDark
                    globalVolume: style.globalVolume*1.3
                    textOutlineColor: style.textOutlineColorDark
                    dropshadowColor: "#000000"
                    dropshadowStreght: 1.4
                }
                CollapseButton { style: style; width: 19; height: 19;  deformation: 0
                    textColor: style.textColorDark
                    outlineColor: style.outlineColorDark
                    buttonColor: style.buttonColorDark
                    globalVolume: style.globalVolume*1.3
                    dropshadowColor: "#000000"
                    dropshadowStreght: 1.4
                    textOutlineColor: style.textOutlineColorDark
                }
                CollapseButton { style: style; width: 19; height: 19;  deformation: 0
                    textColor: style.textColorDark
                    outlineColor: style.outlineColorDark
                    buttonColor: style.buttonColorDark
                    globalVolume: style.globalVolume*1.3
                    dropshadowColor: "#000000"
                    dropshadowStreght: 1.4
                    textOutlineColor: style.textOutlineColorDark
                }
            }

            CollapseButton {
                id: collapseButtonb
                property bool expanded: false
                z: 345
                x: parent.width - width - 30
                y: 64
                width: 160
                height: 40

                style: style
                deformation: 2
                textOutlineColor: style.textOutlineColorDark
                textColor: style.textColorDark
                outlineColor: style.outlineColorDark
                buttonColor: style.buttonColorDark
                globalVolume: style.globalVolume*1.3
                text: expanded ? "Restore" : "Collapse"
                dropshadowColor: style.dropShadowColorDark
                dropshadowStreght: 2
                onClicked: {
                    if (expanded) {
                        windowRect2.holleWidth = 40
                        windowRect2.holleHeight = 40
                    } else {
                        windowRect2.holleWidth = 400
                        windowRect2.holleHeight = 250
                    }
                    expanded = !expanded
                }
            }
            CollapseButton {

                property bool expanded: false
                z: 345
                x: parent.width - width - 30
                y: 124+5
                width: 160
                height: 40

                style: style
                textOutlineColor: style.textOutlineColorDark
                textColor: style.textColorDark
                outlineColor: style.outlineColorDark
                buttonColor: style.buttonColorDark
                globalVolume: style.globalVolume*1.3
                dropshadowColor: style.dropShadowColorDark
                dropshadowStreght: 2
                deformation: 2
                highlinght: "#d0b9ae"
                text: expanded ? "Super Smooth" : "Crazy"

                onClicked: {
                    expanded = !expanded
                }
            }
            CollapseButton {
                enabled: false
                property bool expanded: false
                z: 345
                x: parent.width - width - 30
                y: 184+10
                width: 160
                height: 40
                dropshadowStreght: 1.5
                textOutlineColor: style.textOutlineColorDark
                textColor: style.textColorDark
                outlineColor: style.outlineColorDark
                buttonColor: style.buttonColorDark
                globalVolume: style.globalVolume*1.3
                dropshadowColor: style.dropShadowColorLight
                style: style
                deformation: 2

                text: expanded ? "Dissabled" : "Dissabled"
                highlinght: "#56ffffff"
                opacity: 0.9
                textItalic: true
                onClicked: {
                    expanded = !expanded
                }

            }
        }
        WindowRect {
            id: windowRect2
            x: 900
            y: 500
            style: style
            sceneContent: sceneContent
            backgroundItem: background
            windowBgColor: "#e3e0dd"
            shadowColor: style.backgroundColor
            glowBaseColor: "#f4eeec"
            outlineBaseColor: "#fffaf8"

            blurBrightness: 0.2
            textureSource: "./images/texture2.png"
            blurOpacity: blurOpacitySlider.value
            holleShadowColor: style.dropShadowColorLight
            holleWidth: 40
            holleHeight: 40
            Behavior on holleWidth { NumberAnimation { duration: 3000; easing.type: Easing.OutElastic } }
            Behavior on holleHeight { NumberAnimation { duration:4300; easing.type: Easing.OutElastic } }

            Item {
                id: tenPointObject
                z: 220
                x: 90
                y: 120
                width: 160
                height: 50
                property int deformation: 16
                property int radius: Math.min(style.cornerRadius, height/2)
                readonly property real clampedMouseX: Math.max(radius+18, Math.min(width - radius - 18, areaM.mouseX))
                readonly property real clampedMouseXmin: Math.max(radius+2, Math.min(width - radius - 2, areaM.mouseX))
                property real deltaYCenter: areaM.pressed? deformation * Math.min(10/Math.abs(clampedMouseX-clampedMouseXmin),1) : 0
                property real deltaLeft: areaM.pressed? deformation * 1 * Math.pow((width-clampedMouseXmin)/width,2) : 0
                property real deltaRight: areaM.pressed? deformation * 1 * Math.pow((clampedMouseXmin)/width,2) : 0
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
                    NumberAnimation{
                        duration: 1250
                        easing.overshoot: 5
                        easing.type: Easing.OutElastic
                    }
                }
                Behavior on deltaRight {
                    NumberAnimation{
                        duration: 1250
                        easing.overshoot: 5
                        easing.type: Easing.OutElastic
                    }
                }

                MouseArea {
                    id: areaM
                    anchors.fill:parent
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

                Shape {
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        strokeColor: "#ff6a3d"
                        strokeWidth: 2
                        fillColor: "#60ffd0d0"

                        startX: tenPointObject.points[0].x
                        startY: tenPointObject.points[0].y

                        PathCurve {
                            x: tenPointObject.points[1].x
                            y: tenPointObject.points[1].y
                        }
                        PathCurve {
                            x: tenPointObject.points[2].x
                            y: tenPointObject.points[2].y
                        }
                        PathArc {
                            x: tenPointObject.points[3].x
                            y: tenPointObject.points[3].y
                            radiusX: tenPointObject.rightArcRadius
                            radiusY: tenPointObject.rightArcRadius
                        }
                        PathLine {
                            x: tenPointObject.points[4].x
                            y: tenPointObject.points[4].y
                        }
                        PathArc {
                            x: tenPointObject.points[5].x
                            y: tenPointObject.points[5].y
                            radiusX: tenPointObject.rightArcRadius
                            radiusY: tenPointObject.rightArcRadius
                        }
                        PathCurve {
                            x: tenPointObject.points[6].x
                            y: tenPointObject.points[6].y
                        }
                        PathCurve {
                            x: tenPointObject.points[7].x
                            y: tenPointObject.points[7].y
                        }
                        PathArc {
                            x: tenPointObject.points[8].x
                            y: tenPointObject.points[8].y
                            radiusX: tenPointObject.leftArcRadius
                            radiusY: tenPointObject.leftArcRadius
                        }
                        PathLine {
                            x: tenPointObject.points[9].x
                            y: tenPointObject.points[9].y
                        }
                        PathArc {
                            x: tenPointObject.points[0].x
                            y: tenPointObject.points[0].y
                            radiusX: tenPointObject.leftArcRadius
                            radiusY: tenPointObject.leftArcRadius
                        }
                    }
                }

                Repeater {
                    model: tenPointObject.points
                    delegate: Text {
                        required property var modelData
                        text: "+"
                        color: "#ff2f2f"
                        font.pixelSize: 14
                        x: modelData.x - width * 0.5
                        y: modelData.y - height * 0.5
                    }
                }
            }

            Row {
                z: 345
                x: parent.width - width - Math.max(20, style.cornerRadius/1.3) + height/2
                y: 20 - height/2
                spacing: 12

                CollapseButton { style: style; width: 19; height: 19;  deformation: 0 }
                CollapseButton { style: style; width: 19; height: 19;  deformation: 0 }
                CollapseButton { style: style; width: 19; height: 19;  deformation: 0 }
            }

            CollapseButton {
                id: collapseButton
                property bool expanded: false
                z: 345
                x: parent.width - width - 30
                y: 64
                width: 160
                height: 40

                style: style
                deformation: 2
                dropshadowColor: style.dropShadowColorLight
                text: expanded ? "Restore" : "Collapse"

                onClicked: {
                    if (expanded) {
                        windowRect2.holleWidth = 40
                        windowRect2.holleHeight = 40
                    } else {
                        windowRect2.holleWidth = 400
                        windowRect2.holleHeight = 250
                    }
                    expanded = !expanded
                }
            }
            CollapseButton {
               
                property bool expanded: false
                z: 345
                x: parent.width - width - 30
                y: 124+5
                width: 160
                height: 40
                dropshadowColor: style.dropShadowColorLight
                style: style
                deformation: 2
                highlinght: "#d0b9ae"
                text: expanded ? "Smooth" : "Sane"

                onClicked: {
                    expanded = !expanded
                }
            }
            CollapseButton {
                enabled: false
                property bool expanded: false
                z: 345
                x: parent.width - width - 30
                y: 184+10
                width: 160
                height: 40

                style: style
                deformation: 2
                dropshadowColor: "transparent"
                text: "Dissabled"
                highlinght: "#56ffffff"
                opacity: 0.9
                textItalic: true
            }
        }
    } // end windowRectScaled


    Column {
        x: 30
        y: 30

        spacing: 10
        width: parent.width/10
        Row {
            spacing: 10
            Text {
                text: "Corner Radius: " + Math.round(radiusSlider.value)
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {
                id: radiusSlider
                width: 300
                from: 0
                to: 60
                value: style.cornerRadius
                onValueChanged: style.cornerRadius = Math.round(value)
            }

        }        Row {
            spacing: 10
            Text {
                text: "Texture Opacity: " + Math.round(style.textureOpacity*100)
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {

                width: 300
                from: 0
                to: 0.2
                value: style.textureOpacity
                onValueChanged: style.textureOpacity = value
            }
        }
        Row {
            spacing: 10
            Text {
                text: "Scale: " + style.globalScale.toFixed(1) + "x"
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {
                id: scaleSlider
                width: 300
                from: 1
                to: 4
                value: style.globalScale
                onValueChanged: style.globalScale = value
            }
        }
        Row {
            spacing: 10
            Text {
                text: "Blur Opacity: " + Math.round(blurOpacitySlider.value * 100) + "%"
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {
                id: blurOpacitySlider
                width: 300
                from: 0
                to: 1
                value: 1.0
            }
        }
        Row {
            spacing: 10
            Text {
                text: "Global Volume: " + Math.round(style.globalVolume * 100) + "%"
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {
                id: globalVolumeSlider
                width: 300
                from: 0.8
                to: 1.2
                value: style.globalVolume
                onValueChanged: style.globalVolume = value
            }
        }
    }
}
