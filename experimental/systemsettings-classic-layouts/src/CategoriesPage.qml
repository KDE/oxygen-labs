/*
   SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>

   SPDX-License-Identifier: LGPL-2.0-only
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQml.Models
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.oxygen.systemsettings

Kirigami.ScrollablePage {
    id: mainColumn
    property QtObject navigation: null
    property Item wideSearchHost: null
    readonly property bool searchMode: searchField.text.length > 0
    // The three headings occupy model rows. Budget the remaining space
    // for icons, using the full list even while search is showing results.
    readonly property int headingCount: 3
    readonly property int rowBudget: navigation
        ? Math.floor((categoryView.height - headingCount * 2 * Kirigami.Units.gridUnit)
                     / Math.max(1, navigation.sidebarModel.rowCount() - headingCount))
        : -1

    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    topInset: pageHeader.height

    header: Kirigami.AbstractApplicationHeader {
        id: pageHeader
        background.visible: false // SideBarItem paints the shared header.

        // TODO Plasma 6.6 align size to grid
        height: Math.round((sizeHelper.implicitHeight + Kirigami.Units.smallSpacing * 2) * systemsettings.devicePixelRatio) / systemsettings.devicePixelRatio

        // Not visible; just to get its size so we can match this custom header
        // with the height of a standard header
        QQC2.ToolButton {
            id: sizeHelper
            visible: false
            icon.name: "go-previous"
        }

        contentItem: Item {
            id: searchSlot
            anchors.fill: parent
        }

        // Wide mode has one search bar over both lists.
        property Item searchRow: RowLayout {
            id: rowLayout
            parent: mainColumn.wideSearchHost ?? searchSlot
            // FIXME: left and right anchors shouldn't be needed here, but if
            // they're removed, the layout doesn't span the full width
            anchors.fill: parent
            spacing: Kirigami.Units.smallSpacing

            Keys.onDownPressed: event => {
                categoryView.currentIndex = 0;
                event.accepted = false; // Pass to KeyNavigation.down
            }

            Kirigami.SearchField {
                id: searchField

                focus: !Kirigami.InputMethod.willShowOnActive
                Layout.fillWidth: true
                onTextChanged: {
                    systemsettings.searchModel.filterRegExp = text;
                }

                KeyNavigation.right: hamburgerMenuButton

                KeyNavigation.down: categoryView

                KeyNavigation.backtab: KeyNavigation.left
                KeyNavigation.tab: KeyNavigation.right

                Keys.onDownPressed: event => rowLayout.Keys.downPressed(event)
                onActiveFocusChanged: {
                    if (activeFocus) {
                        systemsettings.giveFocus();
                    }
                }
            }

            HamburgerMenuButton {
                id: hamburgerMenuButton

                KeyNavigation.left: searchField

                KeyNavigation.down: categoryView

                KeyNavigation.backtab: KeyNavigation.left
                KeyNavigation.tab: KeyNavigation.down

                Keys.onDownPressed: event => rowLayout.Keys.downPressed(event)
            }
        }
    }

    // We don't want it to go into default property and be reparented to a
    // ScrollView, otherwise after clearing search term the scrollbar would
    // appear and shift the fading out placeholder to the left.
    property Item __placeholder: Loader {
        parent: mainColumn
        anchors.centerIn: parent
        width: parent.width - (Kirigami.Units.gridUnit * 4)
        opacity: categoryView.count === 0 ? 1 : 0
        active: opacity > 0
        visible: active
        Behavior on opacity {
            NumberAnimation {
                duration: Kirigami.Units.longDuration
                easing.type: Easing.InOutQuad
            }
        }
        sourceComponent: Kirigami.PlaceholderMessage {
            width: parent.width
            icon.name: "edit-none"
            text: i18nc("A search yielded no results", "No items matching your search")
        }
    }

    Binding {
        target: categoryView
        property: "currentIndex"
        value: mainColumn.searchMode
            ? systemsettings.activeSearchRow
            : mainColumn.navigation?.sidebarRow ?? systemsettings.activeCategoryRow
    }

    ListView {
        id: categoryView

        model: mainColumn.searchMode ? systemsettings.searchModel : (mainColumn.navigation?.sidebarModel ?? systemsettings.categoryModel)

        activeFocusOnTab: true
        keyNavigationWraps: true
        Accessible.role: Accessible.List

        // A direct launch can select a group before the list has a height.
        // Once laid out, keep the heading in view if the selection fits.
        Component.onCompleted: Qt.callLater(() => {
            if (mainColumn.navigation && !mainColumn.searchMode && currentIndex >= 0) {
                positionViewAtBeginning();
                positionViewAtIndex(currentIndex, ListView.Contain);
            }
        })

        KeyNavigation.up: searchField
        KeyNavigation.backtab: hamburgerMenuButton
        Keys.onUpPressed: event => {
            if (categoryView.currentIndex === 0) {
                categoryView.currentIndex = -1;
            }
            event.accepted = false; // Pass to KeyNavigation.up
        }
        Keys.onTabPressed: {
            systemsettings.focusNext();
        }

        section {
            property: "categoryDisplayRole"
            delegate: Loader {
                id: heading
                required property string section
                width: ListView.view.width
                active: section.length > 0
                sourceComponent: mainColumn.navigation ? classicHeading : plasmaHeading

                Component {
                    id: classicHeading
                    OxygenCategoryTitle {
                        text: heading.section
                        Accessible.role: Accessible.Heading
                        Accessible.name: text
                    }
                }
                Component {
                    id: plasmaHeading
                    Kirigami.ListSectionHeader { label: heading.section }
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
                    width: ListView.view?.width ?? 0
                    text: model.display
                    highlighted: ListView.isCurrentItem
                    Accessible.description: index === 0 ? i18n("Quick Settings") : i18n("Open common controls for %1", text)
                    onClicked: mainColumn.navigation.openSidebarItem(index)
                    onFocusChanged: {
                        if (focus) {
                            categoryView.positionViewAtIndex(index, ListView.Contain);
                        }
                    }
                    Keys.onLeftPressed: if (LayoutMirroring.enabled) clicked()
                    Keys.onRightPressed: if (!LayoutMirroring.enabled) clicked()
                }
            }
            DelegateChoice { delegate: categoryView.categoryItem }
        }

        property Component categoryItem: CategoryItem {
            id: delegate

            required property int index
            required property var model
            required property bool isCategory
            required property int depth
            required property bool isKCM
            required property string iconName

            text: model.display
            icon.name: iconName
            rowBudget: mainColumn.searchMode ? -1 : mainColumn.rowBudget

            // The desktop style queries the last index for extra padding.
            // Keep the row stable while search swaps out the entire model.
            Binding on bottomPadding {
                when: !!mainColumn.navigation && !Kirigami.Settings.tabletMode
                value: Kirigami.Units.smallSpacing
            }

            showArrow: {
                if (!isCategory) {
                    return false;
                }
                if (mainColumn.navigation && !mainColumn.searchMode) {
                    return true;
                }
                const modelIndex = delegate.ListView.view.model.index(index, 0)
                return delegate.ListView.view.model.rowCount(modelIndex) > 1
            }
            // Only indent subcategory icons in the search view
            leadingPadding: (depth > 1 && searchField.text.length > 0) ? (( depth - 1 ) * Kirigami.Units.iconSizes.smallMedium) + Kirigami.Units.largeSpacing : 0

            hoverEnabled: !isCategory || !mainColumn.searchMode
            enabled: !isCategory || !mainColumn.searchMode

            highlighted: ListView.isCurrentItem

            onClicked: {
                if (!enabled) { return; }
                if (mainColumn.navigation && !mainColumn.searchMode) {
                    mainColumn.navigation.openSidebarItem(index);
                    return;
                }
                if (isKCM || mainColumn.searchMode || systemsettings.activeCategoryRow !== index) {
                    systemsettings.loadModule(categoryView.model.index(index, 0));
                }
                if (!mainColumn.searchMode && root.pageStack.depth > 1) {
                    root.pageStack.currentIndex = 1;
                }
            }
            onFocusChanged: {
                if (isCategory && mainColumn.searchMode) {
                    return;
                }
                if (focus) {
                    categoryView.positionViewAtIndex(index, ListView.Contain);
                }
            }
            Keys.onEnterPressed: clicked();
            Keys.onReturnPressed: clicked();

            Keys.onLeftPressed: {
                if (LayoutMirroring.enabled) {
                    clicked();
                }
            }
            Keys.onRightPressed: {
                if (!LayoutMirroring.enabled) {
                    clicked();
                }
            }
        }
    }
}
