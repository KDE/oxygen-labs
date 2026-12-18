/*
   SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>
   SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>

   SPDX-License-Identifier: LGPL-2.0-only
*/

import QtQuick 2.15

import org.kde.kirigami 2.20 as Kirigami

Kirigami.ApplicationItem {
    id: root

    readonly property int columnWidth: Kirigami.Units.gridUnit * 15
    implicitWidth: wideScreen ? 2 * columnWidth : columnWidth
    wideScreen: pageStack.depth > 1 && systemsettings.width > Kirigami.Units.gridUnit * 70

    // Only the controls slide between pages. Keep the style's window
    // background and bottom separator fixed to the sidebar during transitions.
    pageStack.background: Rectangle {
        color: root.color

        Kirigami.AbstractApplicationHeader {
            width: parent.width
            height: root.headerHeight
        }
    }

    pageStack.initialPage: mainColumn
    pageStack.defaultColumnWidth: columnWidth
    // Kirigami owns each page's transform. If the subpage was already in
    // view, slide the whole pair so the main list enters beside it.
    pageStack.transform: Translate {
        x: root.pageStack.currentIndex === 1 ? root.revealOffset : 0
    }

    property QtObject groupNavigation: null
    property real revealOffset: 0
    property alias searchMode: mainColumn.searchMode
    readonly property real headerHeight: mainColumn.header.height

    Kirigami.AbstractApplicationHeader {
        id: wideHeader
        visible: root.wideScreen && !!root.groupNavigation
        width: parent.width - Math.abs(root.revealOffset)
        height: root.headerHeight
        z: 2
        contentItem: Item {
            id: searchHost
            anchors.fill: parent
        }
    }

    CategoriesPage {
        id: mainColumn
        wideSearchHost: wideHeader.visible ? searchHost : null
        navigation: root.groupNavigation
        focus: true
    }

    SubCategoryPage {
        id: subCategoryColumn
        slideOffset: root.pageStack.currentIndex === 0 ? root.revealOffset : 0
        rowBudget: mainColumn.rowBudget
        navigation: root.groupNavigation
        enabled: pageStack.visibleItems.includes(subCategoryColumn)
    }
}
