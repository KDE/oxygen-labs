import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Shapes

Button {
    id: root

    required property var style
    property bool dark: false
    property bool textItalic: false
    property string textFontFamily: "Open Sans"
    property int textPixelSize: 14
    property bool textBold: false
    property real buttonMouseX: width * 0.5
    property alias highlinght: collapseButtonGlow.fillColor

    function clamp01(v) { return Math.max(0, Math.min(1, v)) }
    property color  outlineColor: dark ? style.outlineColorDark : style.outlineColorLight
    property color textOutlineColor: dark ? style.textOutlineColorDark : style.textOutlineColorLight
    property color buttonColor: dark ? style.buttonColorDark : style.buttonColorLight
    property color textColor: dark ? style.textColorDark : style.textColorLight
    property color dropshadowColor: "#000000"
    property real dropshadowStreght: 1
    property int deformation: 3
    property real cornerRadius: style.cornerRadius - 4
    property real labelOffset: down ? 2 : 0
    Behavior on labelOffset {
        NumberAnimation { easing.overshoot: 2; duration: 190; easing.type: Easing.OutBack }
    }

    property real globalVolume: root.style.globalVolume * (dark ? 1.3 : 1)
    flat: true

    background: Item {

        ButtonShape {
            id: collapseButtonShadowSource

            property real yv: (root.down ? -1 : 1 )
            anchors.fill: parent
            anchors.topMargin: marginValue + yv + 4 - (root.pressed? 3:-2)
            anchors.rightMargin:  marginValue
            anchors.leftMargin: marginValue
            anchors.bottomMargin:  marginValue - yv - 4 - (root.pressed? 3:-2)
            marginValue: 1 - root.dropshadowStreght/1.3 - yv
            Behavior on yv {
                NumberAnimation { easing.overshoot: 2; duration: 100; easing.type: Easing.OutBack }
            }
            width: parent.width - 2
            height: parent.height - 2
            visible: false
            deformation:root.deformation + 5
            cornerRadius: buttonBody.cornerRInner
            fillColor: root.dropshadowColor
            bodyLayer: buttonBody

            mouseX: root.pressX
            isPressed: root.down
            z:22
        }

        MultiEffect {

            anchors.fill: collapseButtonShadowSource
            source: collapseButtonShadowSource
            blurEnabled: true
            blurMax: 35 - root.dropshadowStreght * 6
            blur: 1 - (root.pressed? 0.5 : 0 )
            opacity:  root.dropshadowStreght/3 + 0.3

        }

        ButtonShapeGlow {
            id: collapseButtonGlow
            visible: false
            layer.enabled: true
            deformation: root.deformation
            x: -4
            y: root.down ? 0 : -4

            Behavior on y {
                NumberAnimation { easing.overshoot: 2; duration: 100; easing.type: Easing.OutBack }
            }
            fillColor: "#e454c8"
            width: parent.width+8
            height: parent.height+8
            cornerRadius:  buttonBody.cornerRInner + 8
            bodyLayer: buttonBody

            mouseX: root.pressX

            isPressed: root.down
        }



        MultiEffect {
            opacity: root.hovered? 1 : 0
            Behavior on opacity{
                NumberAnimation {}
            }

            anchors.fill: collapseButtonGlow
            source: collapseButtonGlow
            blurEnabled: true
            blurMax: 22
            blur: root.down ? 0.5 : 0.8
            blurMultiplier: 1.5
            maskEnabled: true
            maskSource:maskGlowbutton
            maskSpreadAtMin: 1.0
            maskThresholdMin: 0.5
            Behavior on blur {
                NumberAnimation { easing.overshoot: 2; duration: 100; easing.type: Easing.OutBack }
            }
        }       MultiEffect {
            opacity: root.hovered? 0: 0
            Behavior on opacity{
                NumberAnimation {}
            }
            z:37

            anchors.fill: collapseButtonGlow
            source: collapseButtonGlow
            blurEnabled: true
            blurMax: 22
            blur: root.down ? 0.5 : 0.8
            blurMultiplier: 1.5
            maskEnabled: true
            maskSource: maskGlowbutton
            maskSpreadAtMin: 1.0
            maskThresholdMin: 0.5
            Behavior on blur {
                NumberAnimation { easing.overshoot: 2; duration: 100; easing.type: Easing.OutBack }
            }
        }
        Item {
            id: maskGlowbutton

            property int anima: Math.random()*3000
            SequentialAnimation {
                running: (root.hovered && !root.pressed)
                loops:-1
                NumberAnimation {
                    target: maskGlowbutton
                    property: "anima"
                    duration: 38000
                    easing.type: Easing.Linear
                    to: 3520 + Math.random()*3000
                }
                NumberAnimation {
                    target: maskGlowbutton
                    property: "anima"
                    duration: 38000
                    easing.type: Easing.Linear
                    to: 1000 + Math.random()*3000
                }
            }
            visible: false
            layer.enabled: true
            anchors.fill:collapseButtonGlow
            anchors.margins: -30
            Shape {
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeWidth: 0
                    fillGradient: RadialGradient {
                        centerX: root.pressX+ maskGlowbutton.width * 0.5 + Math.cos(maskGlowbutton.anima/490) * 90
                        centerY: maskGlowbutton.height * 0.5 + Math.sin(maskGlowbutton.anima/250) * 90 + 90
                        centerRadius: maskGlowbutton.width* 0.7
                        focalX: centerX
                        focalY: centerY - 9
                        focalRadius: Math.max(maskGlowbutton.width, maskGlowbutton.height) * 0.5
                        GradientStop { position: 0; color: "#ffffff" }
                        GradientStop { position: 0.6; color: "#60ffffff" }
                        GradientStop { position: 1; color: "#00000000" }
                        spread : ShapeGradient.ReflectSpread
                    }
                    startX: 0
                    startY: 0
                    PathLine {
                        x: maskGlowbutton.width 
                        y: 0
                    }  
                    PathLine {
                        x: maskGlowbutton.width 
                        y: maskGlowbutton.height
                    }
                    PathLine {
                        x: 0
                        y: maskGlowbutton.height
                    }
                    PathLine {
                        x: 0
                        y: 0
                    }
                }
            }
        }

        Item {
            id: buttonBody
            // Fade the face and rim as one surface. The glow extends beyond it.
            layer.enabled: root.background.opacity > 0 && root.background.opacity < 1
            width: parent.width
            height: parent.height
            y: root.down ? 2 : 0
            Behavior on y {
                NumberAnimation { easing.overshoot: 2; duration: 150; easing.type: Easing.OutBack }
            }

            readonly property real cornerR: Math.max(0, Math.min(root.cornerRadius, width / 2, height / 2))
            readonly property real cornerRInner: Math.max(0, cornerR - 1)
            property real pressCurveInset: 4
            property real pressXRatio: 0.5
            property real propagationPressed: 50





            Connections {
                target: root
                function onDownChanged() {
                    if (root.down && buttonBody.width > 0) {
                        buttonBody.pressXRatio = root.clamp01(root.buttonMouseX / buttonBody.width)
                    }
                }
            }
            Item {
                id: outerShape
                anchors.fill: parent
                scale: 0.5


            ButtonShape {

                anchors.fill: parent
                cornerRadius: buttonBody.cornerR
                marginValue: 0
                deformation:root.deformation
                fillGradient: LinearGradient {
                    x1: 0
                    y1: 0
                    x2: 0
                    y2: outerShape.height
                    GradientStop { position: 0.0; color: Qt.lighter(root.outlineColor, (1.05 * root.globalVolume) ) }
                    GradientStop { position: 0.9; color: root.outlineColor }
                    GradientStop { position: 1.0; color: Qt.darker(root.outlineColor, (1.05 * root.globalVolume)) }
                }
                bodyLayer: buttonBody
                mouseX: root.pressX
                isPressed: root.down
                scale: 2
            }
            }
            Item {
                id: innerShape
                anchors.fill: parent
                scale: 0.5
            ButtonShape {

                anchors.fill: parent
                cornerRadius: buttonBody.cornerRInner
                marginValue: 1
                deformation:root.deformation

                fillGradient: LinearGradient {
                    x1: 0
                    y1: 0
                    x2: 0
                    y2: innerShape.height
                    GradientStop { position: 0.0; color: Qt.lighter(root.buttonColor, 1.03 * root.globalVolume) }
                    GradientStop { position: 1.0; color: Qt.darker(root.buttonColor, 1.02 * root.globalVolume) }
                }
                bodyLayer: buttonBody

                mouseX: root.pressX

                isPressed: root.down
                scale: 2
            }
            }
        }
    }

    contentItem: Item {
        Item {
            width: parent.width
            height: parent.height
            y: root.labelOffset - 1
            z: 32423432423
            opacity: root.enabled? 1:0.6

            Text {
                anchors.fill: parent
                anchors.topMargin: 2
                text: root.text
                color:  root.textOutlineColor
                font.italic: root.textItalic
                styleColor: root.textOutlineColor
                style: Text.Outline
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                opacity: 0.5
                renderType: Text.QtRendering
            }

            Text {
                anchors.fill: parent
                text: root.text
                color: root.textColor
                font.pixelSize: root.textPixelSize
                font.italic: root.textItalic
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                renderType: Text.QtRendering
            }
        }
    }
}
