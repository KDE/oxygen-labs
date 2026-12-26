pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import "qq2Styling"

ListView {
    id: tasks

    required property MaterialWindow host
    property CollapseButton hoveredTask
    readonly property int rowHeight: 31
    readonly property real rowRadius: Math.max(0, Math.min(host.holleCornerRadius - anchors.margins, rowHeight / 2, width / 2))
    signal rowPressed()
    readonly property list<color> dotTop: ["#92cc8e", "#f0d95e", "#df9a61"]
    readonly property list<color> dotBottom: ["#52b9ce", "#df996e", "#c758ba"]

    anchors.fill: parent
    anchors.margins: 6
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

    delegate: CollapseButton {
        id: task

        required property int index
        required property string title
        required property int tone

        width: tasks.width
        height: tasks.rowHeight
        style: tasks.host.style
        dark: tasks.host.dark
        cornerRadius: tasks.rowRadius
        deformation: 2
        dropshadowColor: tasks.host.holleShadowColor
        dropshadowStreght: dark ? 2 : 1
        topPadding: 4 + labelOffset
        bottomPadding: 4 - labelOffset
        horizontalPadding: 6
        leftPadding: horizontalPadding + (hovered ? 3 : 0)
        // Keep the label width constant as it moves.
        rightPadding: 2 * horizontalPadding - leftPadding
        Behavior on leftPadding {
            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
        }
        leftInset: 0
        rightInset: 0
        topInset: -2
        bottomInset: -2
        hoverEnabled: true
        onHoveredChanged: {
            if (hovered)
                tasks.hoveredTask = task
            else if (tasks.hoveredTask === task)
                tasks.hoveredTask = null
        }
        highlighted: ListView.isCurrentItem
        z: highlighted ? 2 : 1
        background.opacity: {
            if (highlighted)
                return tasks.hoveredTask && tasks.hoveredTask !== task ? 0.75 : 1
            return down ? 0.75 : hovered ? 0.25 : 0
        }
        Behavior on background.opacity {
            NumberAnimation { duration: 150; easing.type: Easing.InOutQuad }
        }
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
                color: task.textColor
                font.pixelSize: task.textPixelSize
                renderType: Text.NativeRendering
                width: Math.min(implicitWidth, task.availableWidth - parent.spacing - dot.width)
                elide: Text.ElideRight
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
                    opacity: task.highlighted ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: 150 } }
                }
            }
        }

        ToolTip.visible: hovered && label.truncated
        ToolTip.delay: 600
        ToolTip.text: title
    }
}
