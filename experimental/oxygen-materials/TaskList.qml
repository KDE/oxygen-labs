pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import "qq2Styling"

ListView {
    id: tasks

    required property MaterialWindow host
    readonly property int rowHeight: 31
    readonly property int baseMargin: 6
    readonly property real radiusExcess: Math.max(0, host.holleCornerRadius - baseMargin - rowHeight / 2)
    readonly property real rowRadius: Math.max(0, Math.min(host.holleCornerRadius - anchors.margins, rowHeight / 2, width / 2))
    signal rowPressed()
    readonly property list<color> dotTop: ["#92cc8e", "#f0d95e", "#df9a61"]
    readonly property list<color> dotBottom: ["#52b9ce", "#df996e", "#c758ba"]

    anchors.fill: parent
    // Keep the same clearance on the diagonal when the button radius reaches its limit.
    anchors.margins: baseMargin + Math.ceil(radiusExcess * (1 - Math.SQRT1_2))
    visible: width >= 60 && height >= rowHeight
    boundsBehavior: Flickable.StopAtBounds
    currentIndex: -1
    keyNavigationEnabled: true
    activeFocusOnTab: true
    ScrollIndicator.vertical: ScrollIndicator {}

    model: ListModel {
        ListElement { title: qsTr("Buy groceries"); tone: 0 }
        ListElement { title: qsTr("Finish project report"); tone: 1 }
        ListElement { title: qsTr("Call dentist for appointment"); tone: 2 }
        ListElement { title: qsTr("Walk the dog"); tone: 0 }
        ListElement { title: qsTr("Review pull requests"); tone: 1 }
        ListElement { title: qsTr("Pay electricity bill"); tone: 2 }
        ListElement { title: qsTr("Schedule team meeting for next sprint"); tone: 1 }
        ListElement { title: qsTr("Clean the garage"); tone: 2 }
        ListElement { title: qsTr("Buy birthday gift for Sarah"); tone: 0 }
        ListElement { title: qsTr("Update resume and LinkedIn profile"); tone: 1 }
        ListElement { title: qsTr("Prepare presentation for client demo"); tone: 2 }
        ListElement { title: qsTr("Water the plants"); tone: 1 }
        ListElement { title: qsTr("Read 20 pages of current book"); tone: 2 }
        ListElement { title: qsTr("Book flights for August vacation"); tone: 0 }
        ListElement { title: qsTr("Set up new development environment"); tone: 1 }
    }

    // Keep one button in list coordinates, behind the labels, even when rows are recycled.
    CollapseButton {
        id: selection

        readonly property ItemDelegate selectedRow: tasks.currentItem as ItemDelegate
        property real slideY: tasks.originY + tasks.currentIndex * tasks.rowHeight
        // Soften the bounce only where the button would leave the list.
        readonly property real bounceLimit: tasks.baseMargin / 2
        readonly property real edgeY: Math.max(tasks.originY, Math.min(slideY,
            tasks.originY + Math.max(tasks.height, tasks.contentHeight) - height))

        parent: tasks.contentItem
        visible: tasks.currentIndex >= 0
        y: edgeY + bounceLimit * Math.tanh((slideY - edgeY) / bounceLimit)
        width: tasks.width
        height: tasks.rowHeight
        focusPolicy: Qt.NoFocus
        Accessible.ignored: true
        down: selectedRow?.down ?? false
        buttonMouseX: selectedRow?.pressX ?? width / 2
        glowVisible: down
        style: tasks.host.style
        dark: tasks.host.dark
        cornerRadius: tasks.rowRadius
        deformation: 2
        dropshadowColor: tasks.host.holleShadowColor
        dropshadowStreght: dark ? 2 : 1
        leftInset: 0
        rightInset: 0
        topInset: -2
        bottomInset: -2

        Behavior on slideY {
            id: slide
            // Measure from the current position if a click interrupts the slide.
            property real rows: 0
            onTargetValueChanged: rows = Math.abs(targetValue - selection.y) / tasks.rowHeight
            enabled: tasks.currentIndex >= 0 && selection.slideY > -tasks.rowHeight
            NumberAnimation {
                duration: (16*4 + 8 * slide.rows)
                easing.bezierCurve: [0.35,-0.0188,0.34,1.04,0.76,1.05,0.8,1.05,0.92,0.988,0.95,0.994,0.98,0.991,0.97,0.997,1,1]
            }
        }
    }

    delegate: ItemDelegate {
        id: task

        required property int index
        required property string title
        required property int tone
        readonly property real labelOffset: highlighted ? selection.labelOffset : 0

        width: tasks.width
        height: tasks.rowHeight
        background: null
        topPadding: 4 + labelOffset
        bottomPadding: 4 - labelOffset
        horizontalPadding: 6
        leftPadding: horizontalPadding + (hovered ? 3 : 0)
        // Keep the label width constant as it moves.
        rightPadding: 2 * horizontalPadding - leftPadding
        Behavior on leftPadding {
            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
        }
        hoverEnabled: true
        highlighted: ListView.isCurrentItem
        Accessible.role: Accessible.ListItem
        Accessible.name: title
        Accessible.selected: highlighted
        onPressed: tasks.rowPressed()
        onClicked: {
            tasks.currentIndex = index
            tasks.forceActiveFocus(Qt.MouseFocusReason)
        }

        contentItem: Row {
            spacing: 5
            Text {
                id: label
                anchors.verticalCenter: parent.verticalCenter
                text: task.title
                color: task.hovered ? (selection.dark ? "white" : "black") : selection.textColor
                font.pixelSize: selection.textPixelSize
                renderType: Text.NativeRendering
                width: Math.min(implicitWidth, task.availableWidth - parent.spacing - dot.width)
                elide: Text.ElideRight

                Rectangle {
                    z: -1
                    visible: task.hovered
                    anchors.fill: parent
                    anchors.margins: -2
                    anchors.leftMargin: -4
                    anchors.rightMargin: -3
                    radius: 4
                    color: selection.dark ? "#30000000" : "#28ffffff"
                }
            }
            Rectangle {
                id: dot
                anchors.verticalCenter: parent.verticalCenter
                width: 12
                height: width
                radius: width / 2
                gradient: Gradient {
                    GradientStop { position: 0; color: tasks.dotTop[task.tone] }
                    GradientStop { position: 1; color: tasks.dotBottom[task.tone] }
                }
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -1
                    radius: width / 2
                    color: "transparent"
                    border.color: "#ddffffff"
                    visible: task.highlighted
                }
            }
        }

        ToolTip.visible: hovered && label.truncated
        ToolTip.delay: 600
        ToolTip.text: title
    }
}
