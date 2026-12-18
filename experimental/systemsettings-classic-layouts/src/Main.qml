/*
   SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>
   SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>

   SPDX-License-Identifier: LGPL-2.0-only
*/

import QtQuick 2.15

import org.kde.kirigami 2.20 as Kirigami

Item {
    id: root

    // properties, signals and methods used by C++ backend

    property alias groupNavigation: sideBar.groupNavigation
    property alias navigationEnabled: sideBar.enabled
    readonly property real headerHeight: sideBar.headerHeight
    readonly property color dividerColor: separator.color

    implicitHeight: sideBar.implicitHeight
    implicitWidth: sideBar.implicitWidth - Math.round(sideBar.columnWidth * hiddenFraction)
    clip: true

    // Reveal a full-size list from the side. The labels and icons never
    // have to fit a narrower column while the window crosses the threshold.
    property real hiddenFraction: 0
    NumberAnimation on hiddenFraction {
        id: reveal
        running: false
        from: 1
        to: 0
        duration: Kirigami.Units.longDuration
        easing.type: Easing.OutCubic
    }

    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true

    // Extend the styled header under the separator, including its top margin.
    SideBarItem {
        id: sideBar

        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: sideBar.implicitWidth
        onWideScreenChanged: {
            if (wideScreen && groupNavigation && enabled && reveal.duration > 0) {
                reveal.restart();
            } else {
                reveal.stop();
                root.hiddenFraction = 0;
            }
        }
        x: LayoutMirroring.enabled ? root.width - width : 0
        revealOffset: (LayoutMirroring.enabled ? -1 : 1) * Math.min(0, root.width - width)
    }

    Kirigami.Separator {
        z: 1
        anchors {
            top: parent.top
            topMargin: Kirigami.Units.largeSpacing
            right: parent.right
        }
        height: sideBar.pageStack.currentItem?.header.height - Kirigami.Units.largeSpacing * 2
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Header
    }

    Kirigami.Separator {
        id: separator
        z: 1
        anchors {
            top: parent.top
            topMargin: sideBar.pageStack.currentItem?.header.height - Math.round(separator.width * systemsettings.devicePixelRatio) / systemsettings.devicePixelRatio
            right: parent.right
            bottom: parent.bottom
        }

        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Header
    }
}
