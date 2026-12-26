pragma ComponentBehavior: Bound
// no idea how
import QtQuick
import "qq2Styling"

WindowRect {
    id: root

    property bool dark: false
    property int cornerRadius: root.style.cornerRadius + 1
    frameRadius: Math.max(0, Math.min(cornerRadius, width / 2, height / 2))
    default property alias contentData: content.data

    windowBgColor: dark ? style.backgroundColor : "#e3e0dd"
    glowBaseColor: dark ? "#41332c" : "#f4eeec"
    outlineBaseColor: dark ? "#9f7865" : "#fffaf8"
    mouseGlowColor: dark ? "#eae0dd" : "#8a4dff"
    blurBrightness: dark ? -0.4 : 0.2
    textureSource: dark ? "./images/texture.png" : "./images/texture2.png"
    holleShadowColor: dark ? style.dropShadowColorDark : style.dropShadowColorLight
    holleWidth: dark ? 300 : 40
    holleHeight: dark ? 300 : 40

    Behavior on holleWidth {
        enabled: !root.resizingHolle
        NumberAnimation { duration: 3000; easing.type: Easing.OutElastic }
    }
    Behavior on holleHeight {
        enabled: !root.resizingHolle
        NumberAnimation { duration: 4300; easing.type: Easing.OutElastic }
    }

    Item {
        id: content
        anchors.fill: parent
        z: 3
    }

    Row {
        z: 345
        x: parent.width - width - Math.max(20, root.insetRadius / 1.3) + height / 2
        y: 20 - height / 2
        spacing: 12

        Repeater {
            model: 3
            delegate: CollapseButton {
                width: 19
                height: 19
                deformation: 0
                style: root.style
                dark: root.dark
                dropshadowStreght: dark ? 1.4 : 1
            }
        }
    }
}
