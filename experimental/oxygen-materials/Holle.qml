pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

Item {
    id: holle
    required property var panel
    required property real cornerRadius
    required property real windowCornerRadius
    required property real topGap
    required property real rightGap
    property alias cutoutContent: cutoutBody.data
    readonly property int maskPadding: 60
    // Keep the layer alive when resizing temporarily hides the list.
    readonly property bool hasContent: cutoutBody.children.length > 0
    readonly property real shadowOverContent: hasContent ? 0.45 : 0

    // The rounded tip must still reach inside the window.
    readonly property real tipRadius: Math.max(0, Math.min(cornerRadius, width / 2, height / 2))
    readonly property real contactDistance: windowCornerRadius + tipRadius
    readonly property bool intersectsFrame: contactDistance === 0
        || Math.hypot(Math.max(0, contactDistance - width), Math.max(0, contactDistance - height)) < contactDistance
    z: 34

    RoundedRectShape {
        id: holleOutline
        anchors.fill: holle
        anchors.leftMargin: -0.5
        anchors.bottomMargin: -0.5
        z: 7
        r: holle.cornerRadius
        bottomLeftRadius: holle.windowCornerRadius
        topGap: holle.topGap
        rightGap: holle.rightGap
        fillColor: Qt.rgba(holle.panel.windowBgColor.r, holle.panel.windowBgColor.g, holle.panel.windowBgColor.b, 1 - holle.panel.blurOpacity)
        strokeColor: Qt.darker(holle.panel.outlineBaseColor, 1.4)
    }
    Item{
        z:3243
        id: holleOutlineShadow
        anchors.fill: mirrorSource
        visible: false
        layer.enabled: true
        RoundedRectShape {
            id: holleOutlineShadowShape
            anchors.fill: parent
            anchors.margins: holle.maskPadding
            r: holle.cornerRadius
            bottomLeftRadius: holle.windowCornerRadius
            topGap: holle.topGap
            rightGap: holle.rightGap
            fillColor: "transparent"
            strokeWidth: 13
            strokeColor: holle.panel.holleShadowColor
        }
    }
    
    MultiEffect {
        id: holleOutlineShadowBlur
        visible: false
        layer.enabled: true
        anchors.fill: holleOutlineShadow
        source: holleOutlineShadow
        blurEnabled: true
        blurMax: 32
        blur: 1
    }
    
    Item {
        z: 3
        id: hollemaskshadow
        anchors.fill: mirrorSource
        visible: false
        layer.enabled: true
        Item {
            anchors.fill: parent
            anchors.margins: holle.maskPadding
            RoundedRectShape {
                id: hollemaskshadowShape
                anchors.fill: parent
                anchors.leftMargin: -0.5
                anchors.bottomMargin: -0.5
                r: holle.cornerRadius
                bottomLeftRadius: holle.windowCornerRadius
                topGap: holle.topGap
                rightGap: holle.rightGap
                fillGradient: LinearGradient {
                    x1: (hollemaskshadowShape.width+hollemaskshadowShape.height)/2;
                    y1: (hollemaskshadowShape.height-hollemaskshadowShape.width)/2;
                    x2: (hollemaskshadowShape.width-hollemaskshadowShape.height)/2;
                    y2: (hollemaskshadowShape.height+hollemaskshadowShape.width)/2;
                    GradientStop { position: 0.0; color: "#ffff00" }
                    GradientStop { position: 0.35; color: "#ffff10" }
                    GradientStop { position: 0.59; color: "#00ffff00" }
                    GradientStop { position: 1.0; color: "#00ffff00" }
                }
                strokeColor: "#00000000"
            }
        }
    }
    
    OpacityMaskBlue {
        id: shadowMaskResult
        z: 345
        anchors.fill: mirrorSource
        source: holleOutlineShadowBlur
        maskSource: hollemaskshadow
        opacity: 1 - holle.shadowOverContent
    }
    
    Item {
        z: 34
        id: hollemask
        opacity: 0
        anchors.fill: mirrorSource
        layer.enabled: true
        Item {
            anchors.fill: parent
            anchors.margins: holle.maskPadding
            RoundedRectShape {
                anchors.fill: parent
                anchors.leftMargin: -0.5
                anchors.bottomMargin: -0.5
                r: holle.cornerRadius
                bottomLeftRadius: holle.windowCornerRadius
                topGap: holle.topGap
                rightGap: holle.rightGap
                fillColor: "#ffff00" // blue channel is used for masking, so its set to zero for it to work full blue = full trasparency.
                strokeColor: "#00000000"
            }
        }
    }
    
    WindowBackdrop {
        id: mirrorSource
        anchors.fill: parent
        anchors.margins: -holle.maskPadding
        panel: holle.panel
        desktop: holle.panel.sceneContent
        sceneScale: holle.panel.style.globalScale
        // Sample the central two thirds of the padded cutout in window-stack coordinates.
        sampleArea: Qt.rect(holle.panel.x + holle.x + x + width / 6,
                            holle.panel.y + holle.y + y + height / 6,
                            width * 2 / 3, height * 2 / 3)
    }
    MultiEffect {
        z: 3
        visible: false
        id: maskingblur
        blurEnabled: true
        blurMax: 64
        blur: 1
        blurMultiplier: 2
        anchors.fill: mirrorSource
        source: mirrorSource
        brightness: holle.panel.blurBrightness
    }
    
    ShaderEffectSource {
        id: maskingblurCapture
        visible: false
        anchors.fill: mirrorSource
        sourceItem: maskingblur
        live: true
    }
    
    OpacityMaskBlue {
        anchors.fill: mirrorSource
        source: maskingblurCapture
        maskSource: hollemask
        opacity: holle.panel.blurOpacity
    }

    // Keep the content layer and the backdrop mask in the same padded coordinates.
    Item {
        id: contentLayer
        anchors.fill: hollemask
        z: shadowMaskResult.z + 1
        layer.enabled: holle.hasContent
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: hollemask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }

        Item {
            id: cutoutBody
            anchors.fill: parent
            anchors.margins: holle.maskPadding
            anchors.topMargin: anchors.margins + 2
        }
    }

    // Share the existing blur and mask across both sides of the content.
    OpacityMaskBlue {
        z: contentLayer.z + 1
        anchors.fill: mirrorSource
        source: holleOutlineShadowBlur
        maskSource: hollemaskshadow
        opacity: holle.shadowOverContent
    }
}
