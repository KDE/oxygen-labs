import QtQuick
import "qq2Styling"

Column {
    id: samples

    required property MaterialWindow host
    property WindowRect collapseTarget: host

    x: parent.width - width - 30
    y: 64
    spacing: 25

    CollapseButton {
        property bool expanded: false
        width: 160
        height: 40
        style: samples.host.style
        dark: samples.host.dark
        deformation: 2
        dropshadowColor: samples.host.holleShadowColor
        dropshadowStreght: dark ? 2 : 1
        text: expanded ? "Restore" : "Collapse"
        onClicked: {
            expanded = !expanded
            samples.collapseTarget.holleWidth = expanded ? 400 : 0
            samples.collapseTarget.holleHeight = expanded ? 250 : 0
        }
    }

    CollapseButton {
        property bool expanded: false
        width: 160
        height: 40
        style: samples.host.style
        dark: samples.host.dark
        deformation: 2
        dropshadowColor: samples.host.holleShadowColor
        dropshadowStreght: dark ? 2 : 1
        highlinght: "#d0b9ae"
        text: dark ? (expanded ? "Super Smooth" : "Crazy") : (expanded ? "Smooth" : "Sane")
        onClicked: expanded = !expanded
    }

    CollapseButton {
        enabled: false
        width: 160
        height: 40
        style: samples.host.style
        dark: samples.host.dark
        deformation: 2
        dropshadowColor: dark ? samples.host.style.dropShadowColorLight : "transparent"
        dropshadowStreght: dark ? 1.5 : 1
        text: "Dissabled"
        highlinght: "#56ffffff"
        opacity: 0.9
        textItalic: true
    }
}
