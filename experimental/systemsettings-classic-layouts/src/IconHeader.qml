// SPDX-License-Identifier: GPL-2.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC
import org.kde.kirigami as Kirigami
import org.kde.systemsettings

Kirigami.AbstractApplicationHeader {
    id: header

    property QtObject navigation
    property QtObject moduleStack
    property bool overview: true
    property string groupTitle
    readonly property bool atRoot: overview && !groupTitle
    property bool noMatches: false
    readonly property int fadeDuration: Kirigami.Units.longDuration
    property int inset: 0
    readonly property int slideDuration: Kirigami.Units.longDuration
    property int panelWindowWidth: 0
    // Leave room for two icons, but give most of the window to the module.
    readonly property int columnWidth: panelWindowWidth > 0
        ? Math.min(15 * Kirigami.Units.gridUnit, Math.max(13 * Kirigami.Units.gridUnit, Math.round(panelWindowWidth / 4)))
        : 15 * Kirigami.Units.gridUnit

    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true

    function focusSearch() {
        search.forceActiveFocus();
        search.selectAll();
    }

    function clearSearch() {
        search.clear();
    }

    // Reserve room for Back in the KCM title bar while a page is open.
    Binding {
        target: header.moduleStack?.globalToolBar ?? null
        property: "titleLeftPadding"
        when: target !== null && header.inset > 0
        value: header.inset + Kirigami.Units.gridUnit
    }
    Binding {
        target: header.moduleStack?.leadingVisibleItem?.globalToolBarItem ?? null
        property: "leftPadding"
        when: target !== null && header.inset > 0
        value: header.inset + Kirigami.Units.mediumSpacing
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: false
            Layout.preferredWidth: header.columnWidth - 2 * Kirigami.Units.mediumSpacing
            Layout.fillHeight: true
            spacing: Kirigami.Units.smallSpacing

            Kirigami.SearchField {
                id: search
                Layout.fillWidth: true
                visible: header.atRoot
                onTextChanged: header.navigation?.filterIcons(text)
                // Filter on typing, but open only on an explicit Enter.
                autoAccept: false
                focusSequences: [] // Ctrl+F also works from an open module.
                Keys.onReturnPressed: header.navigation.firstIcon(true)
                Keys.onEnterPressed: header.navigation.firstIcon(true)
                Keys.onDownPressed: header.navigation.firstIcon(false)
                KeyNavigation.right: menuButton
            }

            QQC.ToolButton {
                id: back
                Layout.fillWidth: true
                visible: !header.atRoot
                implicitHeight: menuButton.implicitHeight
                Accessible.name: overviewLabel.text
                // Match SubCategoryPage. Some native styles paint the button's
                // own icon and text underneath a custom content item.
                contentItem: RowLayout {
                    Kirigami.Icon {
                        source: LayoutMirroring.enabled ? "go-previous-symbolic-rtl" : "go-previous-symbolic"
                        Layout.leftMargin: Kirigami.Units.smallSpacing
                        Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                    }
                    QQC.Label {
                        id: overviewLabel
                        Layout.fillWidth: true
                        text: i18n("Overview")
                        elide: Text.ElideRight
                    }
                }
                onClicked: header.navigation.overview()
                KeyNavigation.right: menuButton
            }

            HamburgerMenuButton {
                id: menuButton
                KeyNavigation.left: header.atRoot ? search : back
            }
        }

        Item { Layout.preferredWidth: Kirigami.Units.mediumSpacing }
        Kirigami.Heading {
            visible: header.overview
            Layout.fillWidth: true
            Layout.leftMargin: Kirigami.Units.gridUnit
            maximumLineCount: 1
            elide: Text.ElideRight
            text: header.groupTitle || (header.noMatches ? i18n("No matching settings") : i18n("All Settings"))
        }
    }

    Kirigami.Separator {
        x: header.LayoutMirroring.enabled ? header.width - header.columnWidth - header.leftPadding
                                          : header.columnWidth - header.leftPadding - width
        height: header.height - Kirigami.Units.largeSpacing * 2
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Header
    }
}
