import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

Item {
    id: windowRect

    required property var style
    required property Item sceneContent
    required property Item backgroundItem
    // The outline extends one pixel beyond the window bounds.
    property real frameRadius: windowRect.style.cornerRadius + 1
    readonly property real insetRadius: Math.max(0, frameRadius - 1)
    property Component textureMaterial
    property url textureSource: "./images/texture.png"
    property real textureOpacity: windowRect.style.textureOpacity
    property alias textureScale: texture.scale
    property color glowBaseColor: "#41332c"
    property color outlineBaseColor: "#9f7865"
    property color windowBgColor: windowRect.style.backgroundColor
    property color shadowColor: windowRect.style.backgroundColor
    property real blurBrightness: -0.4
    property real blurOpacity: 1.0
    property real holleCornerRadius: windowRect.style.cornerRadius
    property color holleShadowColor: "black"
    property real holleWidth: 300
    property real holleHeight: 300
    property alias cutoutContent: cutoutBody.data
    signal raiseRequested()
    onRaiseRequested: windowDrag.bringToFront()
    readonly property bool resizingHolle: resizeArea.resizing
    property bool mouseGlowEnabled: true
    property real mouseGlowRadius: 220
    property color mouseGlowColor: "#8a4dff"
    property real mouseGlowX: width
    property real mouseGlowY: height

    width: 600
    height: 480

    HoverHandler {
        id: mouseTracker
        // HoverHandler does not grab the pointer, so resize cursors on DragResizable edges are unaffected
        onPointChanged: {
            windowRect.mouseGlowX = mouseTracker.point.position.x
            windowRect.mouseGlowY = mouseTracker.point.position.y
        }
        enabled: false
    }

    Item {
        id: mouseGlowOverlay
        z: 2
        anchors.fill: parent
        visible: windowRect.mouseGlowEnabled
        opacity: windowRect.mouseGlowEnabled && mouseTracker.hovered ? 1.0 : 0.0
        enabled: visible

        Behavior on opacity {
            NumberAnimation { duration: 320; easing.type: Easing.InQuad }
        }

        Shape {
            anchors.fill: parent
            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: windowRect.mouseGlowX
                    centerY: windowRect.mouseGlowY
                    centerRadius: windowRect.mouseGlowRadius
                    focalX: centerX
                    focalY: centerY
                    GradientStop {
                        position: 0.0
                        color: Qt.rgba(
                            windowRect.mouseGlowColor.r,
                            windowRect.mouseGlowColor.g,
                            windowRect.mouseGlowColor.b,
                            0.28
                        )
                    }
                    GradientStop { position: 0.6; color: "transparent" }
                }
                startX: 0
                startY: 0
                PathLine { x: mouseGlowOverlay.width; y: 0 }
                PathLine { x: mouseGlowOverlay.width; y: mouseGlowOverlay.height }
                PathLine { x: 0; y: mouseGlowOverlay.height }
                PathLine { x: 0; y: 0 }
            }
        }
    }

    Rectangle {
        id: shadowSource
        anchors.fill: parent
        anchors.margins: -3
        anchors.topMargin: -1
        anchors.bottomMargin: -4
        radius: windowRect.insetRadius - anchors.margins
        color: windowRect.shadowColor
        visible: false
        layer.enabled: true
    }
    Rectangle {
        id: shadowSource2
        anchors.fill: parent
        anchors.margins: -6
        anchors.topMargin: 0
        anchors.bottomMargin: -12
        radius: windowRect.insetRadius - anchors.margins
        color: windowRect.shadowColor
        visible: false
        layer.enabled: true
    }
    MultiEffect {
        id: shadowEffect
        blurEnabled: true
        blurMax: 16
        blur: 1
        source: shadowSource
        anchors.fill: shadowSource
        paddingRect: Qt.rect(20, 20, 20, 20)
        brightness: -0.2
        opacity: 0.6
    }
    MultiEffect {
        id: shadowEffect1
        blurEnabled: true
        blurMax: 96
        blur: 1
        source: shadowSource2
        anchors.fill: shadowSource2
        paddingRect: Qt.rect(20, 20, 20, 20)
        brightness: -0.2
        opacity: 1
    }

    Rectangle {
        id: windowOutline

        gradient: Gradient {
            GradientStop { position: 0.0; color: windowRect.outlineBaseColor }
            GradientStop { position: 0.05; color: Qt.darker(windowRect.outlineBaseColor, 1.4) }
            GradientStop { position: 0.95; color: Qt.darker(windowRect.outlineBaseColor, 1.45) }
            GradientStop { position: 1.0; color: Qt.darker(windowRect.outlineBaseColor, 2.15) }
        }
        radius: windowRect.frameRadius
        anchors.fill: parent
        anchors.margins: -1
        layer.enabled: true
        layer.smooth: true
        layer.textureSize: Qt.size(width * windowRect.style.globalScale, height * windowRect.style.globalScale)
    }

    Rectangle {
        id: windowspace

        anchors.fill: parent
        radius: windowRect.frameRadius
        color: windowRect.windowBgColor
        layer.enabled: true
        layer.smooth: true
        layer.textureSize: Qt.size(width * windowRect.style.globalScale, height * windowRect.style.globalScale)
    }
    Rectangle {
        id: topGlow
        color: materialLoader.active ? windowRect.windowBgColor : "transparent"

        anchors.fill: windowspace
        layer.enabled: true
        // Qt Quick falls back to 8-bit layers on OpenGL 2.x.
        layer.format: materialLoader.active && (GraphicsInfo.api !== GraphicsInfo.OpenGL || GraphicsInfo.majorVersion >= 3)
            ? ShaderEffectSource.RGBA16F : ShaderEffectSource.RGBA8
        layer.smooth: true
        // Procedural glints need one texel per physical display pixel.
        readonly property real renderScale: windowRect.style.globalScale * (materialLoader.active ? Screen.devicePixelRatio : 1)
        layer.textureSize: Qt.size(Math.round(width * renderScale), Math.round(height * renderScale))
        visible: false
        Rectangle {
            id: topGlowRect

            width: 1900
            height: 850
            anchors.horizontalCenter: parent.horizontalCenter
            color: "transparent"
            Shape {
                anchors.fill: parent
                transform: Scale { yScale: 0.3; origin.y: 0 }
                ShapePath {
                    fillGradient: RadialGradient {
                        centerX: topGlowRect.width / 2
                        centerY: 0
                        centerRadius: topGlowRect.width * 0.5
                        focalX: centerX
                        focalY: 0
                        GradientStop { position: 0.0; color: Qt.rgba(windowRect.glowBaseColor.r, windowRect.glowBaseColor.g, windowRect.glowBaseColor.b, 1.0) }
                        GradientStop { position: 0.3; color: Qt.rgba(windowRect.glowBaseColor.r, windowRect.glowBaseColor.g, windowRect.glowBaseColor.b, 0.39) }
                        GradientStop { position: 0.5; color: Qt.rgba(windowRect.glowBaseColor.r, windowRect.glowBaseColor.g, windowRect.glowBaseColor.b, 0.13) }
                        GradientStop { position: 1.0; color: "transparent" }
                    }
                    strokeColor: "transparent"
                    startX: 0; startY: 0
                    PathLine { x: topGlowRect.width; y: 0 }
                    PathLine { x: topGlowRect.width; y: topGlowRect.height }
                    PathLine { x: 0; y: topGlowRect.height }
                    PathLine { x: 0; y: 0 }
                }
            }
        }
        Image {
            id: texture

            source: materialLoader.active ? "" : windowRect.textureSource
            x: 0
            y: 0
            width: windowRect.backgroundItem.width * 4
            height: windowRect.backgroundItem.height * 4
            fillMode: Image.Tile
            opacity: windowRect.textureOpacity
            scale: 0.25
            transformOrigin: Item.TopLeft
        }
        Loader {
            id: materialLoader
            opacity: windowRect.textureOpacity
            anchors.fill: parent
            active: windowRect.textureMaterial !== null
            sourceComponent: windowRect.textureMaterial
        }
    }
    Holle {
        id: holle
        panel: windowRect
        visible: width > 0 && height > 0 && holle.intersectsFrame
        cornerRadius: windowRect.holleCornerRadius
        windowCornerRadius: windowRect.frameRadius
        topGap: Math.max(0, windowRect.height - height)
        rightGap: Math.max(0, windowRect.width - width)
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        x: 0
        width: resizeArea.width
        height: resizeArea.height
        Item {
            id: cutoutBody
            clip: true
            anchors.fill: parent
            anchors.topMargin: 2
            z: holle.contentZ
        }
    }
    MultiEffect {
        id: glowEffect
        maskEnabled: true
        source: topGlow
        maskThresholdMin: 0.2
        maskSource: windowspace
        anchors.fill: windowspace
    }

    DragResizable {
        id: windowDrag
        target: windowRect
        anchors.fill: target
    }
    DragResizable {
        id: resizeArea
        target: resizeArea
        resizeRight: function(w) { windowRect.holleWidth = w }
        resizeTop: function(h, top) { windowRect.holleHeight = h }
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        width: Math.max(0, Math.min(windowRect.holleWidth, maxWidth))
        height: Math.max(0, Math.min(windowRect.holleHeight, maxHeight))
        dragEnabled: false
        leftEdge: false
        bottomEdge: false
        minWidth: 0
        minHeight: 0
        maxWidth: windowRect.width
        maxHeight: windowRect.height

    }
}
