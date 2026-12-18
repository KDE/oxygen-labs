/*
   SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>
   SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>

   SPDX-License-Identifier: LGPL-2.0-only
*/

import QtQuick 2.15

import org.kde.kirigami 2.20 as Kirigami

Kirigami.ApplicationItem {
    id: root

    implicitWidth: wideScreen ? Kirigami.Units.gridUnit * 30 :  Kirigami.Units.gridUnit * 15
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
    pageStack.defaultColumnWidth: wideScreen ? root.width / 2 : root.width

    property QtObject groupNavigation: null
    property alias searchMode: mainColumn.searchMode
    readonly property real headerHeight: mainColumn.header.height

    Kirigami.AbstractApplicationHeader {
        id: wideHeader
        visible: root.wideScreen && !!root.groupNavigation
        width: parent.width
        height: root.headerHeight
        z: 1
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
        rowBudget: mainColumn.rowBudget
        navigation: root.groupNavigation
        enabled: pageStack.visibleItems.includes(subCategoryColumn)
    }
}
