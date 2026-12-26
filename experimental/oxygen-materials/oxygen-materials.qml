pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls


Window {
    width: 1920
    height: 1080
    visible: true
    title: qsTr("Style")
    flags: Qt.FramelessWindowHint

    QtObject {
        id: sceneStyle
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
        id: sceneLayer
        anchors.fill: parent

        Image {
            id: background

            source: "./images/image1.png"
            z: -2
        }

        Item {
            id: scaledContent

            anchors.fill: parent
            transform: Scale {
                xScale: sceneStyle.globalScale
                yScale: sceneStyle.globalScale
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
    } // end sceneLayer

    Item {
        id: windowRectScaled
        anchors.fill: parent
        transform: Scale {
            xScale: sceneStyle.globalScale
            yScale: sceneStyle.globalScale
            origin.x: windowRectScaled.width
            origin.y: windowRectScaled.height
        }

        MaterialWindow {
            id: darkWindow
            x: 400
            y: 340
            style: sceneStyle
            sceneContent: sceneLayer
            backgroundItem: background
            blurOpacity: blurOpacitySlider.value
            dark: true
            cornerRadius: sceneStyle.cornerRadius -12

            SampleButtons {
                host: darkWindow
                collapseTarget: firstLightWindow
            }
        }

        MaterialWindow {
            id: firstLightWindow
            x: 900
            y: 500
            style: sceneStyle
            sceneContent: sceneLayer
            backgroundItem: background
            blurOpacity: blurOpacitySlider.value
            cornerRadius: sceneStyle.cornerRadius -12

            DeformationSample {
                x: 90
                y: 120
                cornerRadius: sceneStyle.cornerRadius
            }
            SampleButtons { host: firstLightWindow }
        }

        MaterialWindow {
            id: secondLightWindow
            x: 680
            y: 204
            width: 1010
            height: 630
            style: sceneStyle
            cornerRadius: sceneStyle.cornerRadius -12
            sceneContent: sceneLayer
            backgroundItem: background
            blurOpacity: blurOpacitySlider.value
            textureMaterial: MotherOfPearl { panel: secondLightWindow }
            holleWidth: 300
            holleCornerRadius: cornerRadius
            holleHeight: height
            blurBrightness: 0.53
            cutoutContent: TaskList {
                host: secondLightWindow
                onRowPressed: secondLightWindow.raiseRequested()
            }
        }
    } // end windowRectScaled


    Column {
        parent: sceneLayer
        z: -1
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
                value: sceneStyle.cornerRadius
                onValueChanged: sceneStyle.cornerRadius = Math.round(value)
            }

        }        Row {
            spacing: 10
            Text {
                text: "Texture Opacity: " + Math.round(sceneStyle.textureOpacity*100)
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {

                width: 300
                from: 0
                to: 0.2
                value: sceneStyle.textureOpacity
                onValueChanged: sceneStyle.textureOpacity = value
            }
        }
        Row {
            spacing: 10
            Text {
                text: "Scale: " + sceneStyle.globalScale.toFixed(1) + "x"
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {
                id: scaleSlider
                width: 300
                from: 1
                to: 4
                value: sceneStyle.globalScale
                onValueChanged: sceneStyle.globalScale = value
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
                text: "Global Volume: " + Math.round(sceneStyle.globalVolume * 100) + "%"
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
            }
            Slider {
                id: globalVolumeSlider
                width: 300
                from: 0.8
                to: 1.2
                value: sceneStyle.globalVolume
                onValueChanged: sceneStyle.globalVolume = value
            }
        }
    }
}
