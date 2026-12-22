import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

Item {
    id: holle
    z: 34

    RoundedRectShape {
        id: holleOutline
        anchors.fill: holle
        anchors.leftMargin: -0.5
        anchors.bottomMargin: -0.5
        z: 7
        r: windowRect.style.cornerRadius - 1
        fillColor: Qt.rgba(windowRect.windowBgColor.r, windowRect.windowBgColor.g, windowRect.windowBgColor.b, 1 - windowRect.blurOpacity)
        strokeColor: Qt.darker(windowRect.outlineBaseColor, 1.4)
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
            anchors.margins: 60
            r: windowRect.style.cornerRadius - 1
            fillColor: "transparent"
            strokeWidth: 13
            strokeColor:  windowRect.holleShadowColor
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
            anchors.margins: 60
            RoundedRectShape {
                id: hollemaskshadowShape
                anchors.fill: parent
                anchors.leftMargin: -0.5
                anchors.bottomMargin: -0.5
                r: windowRect.style.cornerRadius - 1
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
        opacity: 1
    }
    
    Item {
        z: 34
        id: hollemask
        opacity: 0
        anchors.fill: mirrorSource
        layer.enabled: true
        Item {
            anchors.fill: parent
            anchors.margins: 60
            RoundedRectShape {
                anchors.fill: parent
                anchors.leftMargin: -0.5
                anchors.bottomMargin: -0.5
                r: windowRect.style.cornerRadius - 1
                fillColor: "#ffff00" // blue channel is used for masking, so its set to zero for it to work full blue = full trasparency.
                strokeColor: "#00000000"
            }
        }
    }
    
    ShaderEffectSource {
        id: mirrorSource
        opacity: 0
        anchors.fill: parent
        anchors.margins: -60
        sourceItem: windowRect.sceneContent
        live: true
        sourceRect: {
            windowRect.x
            windowRect.y
            holle.x
            holle.y
            holle.width
            holle.height
            var pos = mirrorSource.mapToItem(windowRect.sceneContent, 0, 0)
            return Qt.rect(pos.x+mirrorSource.width/6, pos.y+mirrorSource.height/6, mirrorSource.width-mirrorSource.width/3, mirrorSource.height-mirrorSource.height/3)
        }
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
        brightness: windowRect.blurBrightness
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
        opacity: windowRect.blurOpacity
    }
}
