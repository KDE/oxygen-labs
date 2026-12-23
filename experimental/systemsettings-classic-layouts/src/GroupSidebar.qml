// SPDX-License-Identifier: GPL-2.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.oxygen.systemsettings

// Icon View supplies its own grouped model and title. Share Sidebar View's
// delegate, including its theme, action buttons and changed-setting badges.
Item {
    id: sidebar
    property QtObject navigation
    property var pages: null
    property int selectedRow: -1
    property string groupName
    property string groupIcon

    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true

    function selectPage(row: int) {
        selectedRow = row;
        list.currentIndex = row;
        if (row >= 0)
            list.positionViewAtIndex(row, ListView.Contain);
        else
            list.positionViewAtBeginning();
    }

    SidebarHeading {
        id: heading
        width: parent.width
        text: sidebar.groupName
        icon.name: sidebar.groupIcon
        highlighted: sidebar.selectedRow < 0
        onClicked: sidebar.navigation.openGroupOverview()
    }

    Kirigami.ScrollablePage {
        anchors.fill: parent
        anchors.topMargin: heading.height
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        Kirigami.Theme.inherit: false

        ListView {
            id: list
            model: sidebar.pages
            activeFocusOnTab: true
            keyNavigationWraps: true
            Accessible.role: Accessible.List

            // The group title is the parent. Every entry is its direct child,
            // regardless of the category owner in the original KDE menu.
            delegate: CategoryItem {
                required property int index
                required property var model
                required property string iconName
                text: model.display
                icon.name: iconName
                highlighted: sidebar.selectedRow === index
                onClicked: sidebar.navigation.openGroupPage(index)
                Keys.onEnterPressed: clicked()
                Keys.onReturnPressed: clicked()
                Keys.onRightPressed: LayoutMirroring.enabled ? sidebar.navigation.overview() : clicked()
                Keys.onLeftPressed: LayoutMirroring.enabled ? clicked() : sidebar.navigation.overview()
            }
        }
    }

    Kirigami.Separator {
        id: divider
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Header
    }
}
