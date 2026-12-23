/*
   SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>

   SPDX-License-Identifier: LGPL-2.0-only
*/

pragma ComponentBehavior: Bound

import QtQuick 2.15
import QtQml.Models
import QtQuick.Controls 2.5 as QQC2
import QtQuick.Layouts 1.1

import org.kde.kirigami 2.5 as Kirigami

import org.kde.oxygen.systemsettings

Kirigami.ScrollablePage {
    id: subCategoryColumn
    property QtObject navigation: null
    property int rowBudget: -1
    property real slideOffset: 0
    title: navigation?.sidebarTitle ?? systemsettings.subCategoryModel.title

    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    topInset: pageHeader.height

    header: Kirigami.AbstractApplicationHeader {
        id: pageHeader
        height: subCategoryColumn.navigation ? systemsettings.headerHeight : implicitHeight
        background.visible: false // SideBarItem paints the shared header.

        contentItem: RowLayout {
            id: rowLayout
            // FIXME: left and right anchors shouldn't be needed here, but if
            // they're removed, the layout doesn't span the full width
            anchors.fill: parent
            spacing: Kirigami.Units.smallSpacing

            Keys.onDownPressed: event => {
                subCategoryView.currentIndex = 0;
                event.accepted = false; // Pass to KeyNavigation.down
            }

            // Show a back Button when only one column is visible
            QQC2.ToolButton {
                id: backButton

                implicitHeight: hamburgerMenuButton.implicitHeight
                visible: !applicationWindow().wideScreen

                Layout.fillWidth: true
                padding: Kirigami.Units.smallSpacing

                // Uncomment once QQC2.ToolButton can force-left-align its contents
                // text: subCategoryColumn.title
                // icon.name: LayoutMirroring.enabled ? "go-previous-symbolic-rtl" : "go-previous-symbolic"
                onClicked: {
                    root.pageStack.currentIndex = 0;
                }

                Accessible.name: buttonLabel.text

                // Need a custom content item to left-align everything, because
                // ToolButtons center everything when you force the width to be
                // higher than normal, which looks bad here
                contentItem: RowLayout {
                    Kirigami.Icon {
                        id: backIcon
                        source: LayoutMirroring.enabled ? "go-previous-symbolic-rtl" : "go-previous-symbolic"
                        Layout.leftMargin: Kirigami.Units.smallSpacing
                        Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                        Layout.alignment: Qt.AlignCenter
                    }
                    QQC2.Label {
                        id: buttonLabel
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        text: i18nc("@action:button go back", "Back")
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                    }
                }

                KeyNavigation.right: hamburgerMenuButton
                KeyNavigation.down: subCategoryView
                KeyNavigation.tab: KeyNavigation.right
                Keys.onBacktabPressed: event => {
                    systemsettings.focusPrevious();
                }
                Keys.onDownPressed: event => {
                    rowLayout.Keys.downPressed(event);
                }
            }

            // Show a non-interactive heading when both columns are visible
            Kirigami.Heading {
                visible: !backButton.visible && !subCategoryColumn.navigation
                Layout.fillWidth: true
                Layout.fillHeight: true
                // Don't be too short when the back and burger buttons aren't visible
                Layout.minimumHeight: Math.max(backButton.implicitHeight, hamburgerMenuButton.implicitHeight)
                Layout.leftMargin: backIcon.visible ? 0 : Kirigami.Units.smallSpacing
                level: 3
                text: subCategoryColumn.title
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
            }

            HamburgerMenuButton {
                id: hamburgerMenuButton

                visible: !applicationWindow().wideScreen

                KeyNavigation.left: backButton
                KeyNavigation.down: subCategoryView
                KeyNavigation.backtab: KeyNavigation.left
                KeyNavigation.tab: KeyNavigation.down

                Keys.onDownPressed: event => {
                    rowLayout.Keys.downPressed(event);
                }
            }
        }
    }

    Component {
        id: overviewButton
        SidebarHeading {
            width: parent?.width ?? 0
            text: subCategoryColumn.title
            icon.name: subCategoryColumn.navigation?.sidebarIconName ?? ""
            highlighted: subCategoryColumn.navigation?.sidebarPageRow === -1
            onClicked: subCategoryColumn.navigation.openSidebarItem(subCategoryColumn.navigation.sidebarRow)
        }
    }

    ListView {
        id: subCategoryView
        transform: Translate { x: subCategoryColumn.slideOffset }

        anchors.fill: parent
        model: subCategoryColumn.navigation ? subCategoryColumn.navigation.sidebarPages : systemsettings.subCategoryModel
        currentIndex: subCategoryColumn.navigation?.sidebarPageRow ?? systemsettings.activeSubCategoryRow
        header: subCategoryColumn.navigation ? overviewButton : null
        headerPositioning: ListView.OverlayHeader
        activeFocusOnTab: true
        keyNavigationWraps: true
        Accessible.role: Accessible.List

        KeyNavigation.up: backButton
        KeyNavigation.backtab: hamburgerMenuButton

        Keys.onUpPressed: event => {
            if (subCategoryView.currentIndex === 0) {
                subCategoryView.currentIndex = -1;
            }
            event.accepted = false; // Pass to KeyNavigation.up
        }
        Keys.onTabPressed: event => {
            systemsettings.focusNext();
        }

        function selectGroupPage() {
            const row = subCategoryColumn.navigation?.sidebarPageRow ?? -1;
            currentIndex = row;
            if (row < 0) {
                positionViewAtBeginning();
            } else {
                positionViewAtIndex(row, ListView.Contain);
            }
        }

        onCountChanged: {
            if (subCategoryColumn.navigation) {
                return;
            }
            if (count > 1) {
                if (root.pageStack.depth < 2) {
                    root.pageStack.push(subCategoryColumn);
                }
            } else {
                root.pageStack.pop(mainColumn)
            }
        }

        Connections {
            target: subCategoryColumn.navigation
            function onSidebarSelectionChanged() {
                const nav = subCategoryColumn.navigation;
                if (!nav.sidebarPages) {
                    if (root.pageStack.depth > 1) {
                        root.pageStack.pop(mainColumn);
                    }
                    return;
                }
                if (root.pageStack.depth < 2) {
                    root.pageStack.push(subCategoryColumn);
                }
                root.pageStack.currentIndex = 1;
                // Let the view finish installing its new model before selecting.
                Qt.callLater(subCategoryView.selectGroupPage);
            }
        }

        Connections {
            target: subCategoryColumn.navigation ? null : systemsettings
            function onActiveSubCategoryRowChanged() {
                subCategoryView.currentIndex = systemsettings.activeSubCategoryRow
                if (systemsettings.activeSubCategoryRow >= 0) {
                    if (subCategoryView.count > 1) {
                        subCategoryView.forceActiveFocus();
                    }
                    root.pageStack.currentIndex = 1;
                } else if (root.pageStack.currentIndex > 0) {
                    root.pageStack.currentIndex = 0;
                    if (root.pageStack.depth > 1) {
                        root.pageStack.pop();
                    }
                }
            }
        }

        delegate: DelegateChooser {
            role: "isSidebarHeading"
            DelegateChoice {
                roleValue: true
                SidebarHeading {
                    required property int index
                    required property var model
                    text: model.display
                    highlighted: subCategoryColumn.navigation?.sidebarPageRow === index
                    onClicked: subCategoryColumn.navigation.openGroupPage(index)
                    Keys.onEscapePressed: root.pageStack.currentIndex = 0
                    Keys.onLeftPressed: LayoutMirroring.enabled ? clicked() : root.pageStack.currentIndex = 0
                    Keys.onRightPressed: LayoutMirroring.enabled ? root.pageStack.currentIndex = 0 : clicked()
                }
            }
            DelegateChoice { delegate: subCategoryView.pageItem }
        }

        property Component pageItem: CategoryItem {
            id: delegate

            required property int index
            required property var model
            required property int depth
            required property string iconName

            text: model.display
            icon.name: model.iconName
            auxiliaryAction: model.auxiliaryAction ?? null
            rowBudget: subCategoryColumn.rowBudget

            Binding on bottomPadding {
                when: !!subCategoryColumn.navigation && !Kirigami.Settings.tabletMode
                value: Kirigami.Units.smallSpacing
            }

            // Only the original Plasma model uses nested icon rows.
            leadingPadding: !subCategoryColumn.navigation && depth > 2 ? (( depth - 2 ) * Kirigami.Units.iconSizes.smallMedium) + Kirigami.Units.largeSpacing : 0

            highlighted: subCategoryColumn.navigation
                ? subCategoryColumn.navigation.sidebarPageRow === index
                : ListView.isCurrentItem

            onClicked: {
                if (subCategoryColumn.navigation) {
                    subCategoryColumn.navigation.openGroupPage(index);
                } else {
                    systemsettings.loadModule(subCategoryView.model.index(index, 0));
                }
            }
            onFocusChanged: {
                if (focus) {
                    onCurrentIndexChanged: subCategoryView.positionViewAtIndex(index, ListView.Contain);
                }
            }
            Keys.onEnterPressed: clicked();
            Keys.onReturnPressed: clicked();

            Keys.onEscapePressed: root.pageStack.currentIndex = 0;

            Keys.onLeftPressed: {
                if (LayoutMirroring.enabled) {
                    clicked();
                } else {
                    root.pageStack.currentIndex = 0;
                }
            }
            Keys.onRightPressed: {
                if (!LayoutMirroring.enabled) {
                    clicked();
                } else {
                    root.pageStack.currentIndex = 0;
                }
            }
        }
    }
}
