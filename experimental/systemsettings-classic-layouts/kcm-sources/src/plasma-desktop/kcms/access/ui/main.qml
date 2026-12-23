/*
    SPDX-FileCopyrightText: 2018 Tomaz Canabrava <tcanabrava@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/
pragma ComponentBehavior: Bound

import QtQuick
import "qrc:/oxygen/forms" as Oxygen
import QtQuick.Layouts
import QtQuick.Window
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigami.delegates as KD
import org.kde.kcmutils as KCMUtils
import org.kde.kwindowsystem

KCMUtils.AbstractKCM {
    id: root

    implicitWidth: Kirigami.Units.gridUnit * 45
    implicitHeight: Kirigami.Units.gridUnit * 25

    framedView: integrated
    horizontalPadding: 0
    topPadding: 0
    bottomPadding: 0

    // Only the prototype's Sidebar View takes over the page list. Other
    // hosts keep the KCM's original navigation.
    readonly property var navigation: typeof oxygenNavigation !== "undefined" ? oxygenNavigation : null
    readonly property bool integrated: !!navigation && navigation.sidebarPages === pages
    readonly property int currentRow: integrated ? navigation.sidebarPageRow : -1
    readonly property string vision: i18nc("@title:group", "Vision")
    readonly property string keyboard: i18nc("@title:group", "Keyboard")
    readonly property string pointer: i18nc("@title:group", "Pointer")
    readonly property string alerts: i18nc("@title:group", "Alerts")

    readonly property var selection: currentRow >= 0 ? pages.get(currentRow) : null
    readonly property bool overview: integrated && (!selection || selection.isSidebarHeading)
    title: selection?.display ?? kcm.name

    readonly property var elements: [
        {
            icon: "zoom-in",
            title: i18nc("@title Category name in sidebar", "Zoom & Magnifier"),
            defaultnessKey: "zoomMagnifierIsDefaults",
            section: root.vision,
            componentUrl: Qt.resolvedUrl("ZoomMagnifier.qml")
        },
        {
            icon: "notifications",
            title: i18nc("@title Category name in sidebar", "System Bell"),
            defaultnessKey: "bellIsDefaults",
            section: root.alerts,
            componentUrl: Qt.resolvedUrl("Bell.qml")
        },
        {
            icon: "input-keyboard",
            title: i18nc("@title Category name in sidebar", "Modifier Keys"),
            defaultnessKey: "keyboardModifiersIsDefaults",
            section: root.keyboard,
            componentUrl: Qt.resolvedUrl("ModifierKeys.qml")
        },
        {
            icon: "view-filter",
            title: i18nc("@title Category name in sidebar", "Keyboard Filters"),
            defaultnessKey: "keyboardFiltersIsDefaults",
            section: root.keyboard,
            componentUrl: Qt.resolvedUrl("KeyboardFilters.qml")
        },
        {
            icon: "input-mouse",
            title: i18nc("@title Category name in sidebar", "Mouse Navigation"),
            defaultnessKey: "mouseIsDefaults",
            section: root.pointer,
            componentUrl: Qt.resolvedUrl("MouseNavigation.qml")
        },
        {
            icon: "input-mouse-click-left",
            title: i18nc("@title Category name in sidebar", "Dwell Clicker"),
            defaultnessKey: "dwellClickerIsDefaults",
            section: root.pointer,
            componentUrl: Qt.resolvedUrl("DwellClicker.qml")
        },
        {
            icon: "text-speak",
            title: i18nc("@title Category name in sidebar", "Screen Reader"),
            defaultnessKey: "screenReaderIsDefaults",
            section: root.vision,
            componentUrl: Qt.resolvedUrl("ScreenReader.qml")
        },
        {
            icon: "view-visible",
            title: i18nc("@title Category name in sidebar", "Color Blindness Correction"),
            defaultnessKey: "colorblindnessCorrectionIsDefaults",
            section: root.vision,
            componentUrl: Qt.resolvedUrl("ColorblindnessCorrection.qml")
        },
        {
            icon: "image-invert-symbolic",
            title: i18nc("@title Category name in sidebar, for inverting screen colors", "Invert"),
            defaultnessKey: "invertIsDefaults",
            section: root.vision,
            componentUrl: Qt.resolvedUrl("Invert.qml")
        },
        {
            icon: "cursor-arrow",
            title: i18nc("@title Category name in sidebar, shake pointer to find it", "Shake Pointer"),
            defaultnessKey: "shakeCursorIsDefaults",
            available: KWindowSystem.isPlatformWayland,
            section: root.pointer,
            componentUrl: Qt.resolvedUrl("ShakeCursor.qml")
        }
    ]

    ListModel {
        id: pages

        Component.onCompleted: {
            if (!root.navigation) {
                return;
            }
            for (const section of [root.vision, root.keyboard, root.pointer, root.alerts]) {
                const children = root.elements.filter(item => item.section === section && item.available !== false);
                if (children.length === 0) {
                    continue;
                }
                append({display: section, isSidebarHeading: true, defaultsKey: ""});
                for (const item of children) {
                    append({display: item.title, iconName: item.icon, isSidebarHeading: false, depth: 1,
                            pageUrl: item.componentUrl.toString(), defaultsKey: item.defaultnessKey,
                            showDefaultIndicator: !kcm[item.defaultnessKey]});
                }
            }
            root.navigation.registerModulePages(pages);
        }
    }

    onCurrentRowChanged: scrollView.contentItem.contentY = 0

    // Keep the sidebar's changed-setting badges in sync with Apply and Reset.
    Instantiator {
        model: pages
        delegate: QtObject {
            required property int index
            required property string defaultsKey
            readonly property bool changed: defaultsKey.length > 0 && !kcm[defaultsKey]
            onChangedChanged: pages.setProperty(index, "showDefaultIndicator", changed)
        }
    }

    RowLayout {
        id: mainLayout
        anchors.fill: parent
        spacing: 0

        QQC2.ScrollView {
            id: leftSidePaneBackground
            visible: !root.integrated
            Layout.fillHeight: true
            Layout.minimumWidth: Kirigami.Units.gridUnit * 13

            Kirigami.Theme.colorSet: Kirigami.Theme.View
            Kirigami.Theme.inherit: false

            ListView {
                id: listView
                activeFocusOnTab: true
                clip: true
                keyNavigationEnabled: true
                model: root.elements

                delegate: QQC2.ItemDelegate {
                    id: baseDelegate

                    required property int index
                    required property var modelData

                    width: listView.width

                    highlighted: listView.currentIndex === index

                    icon.name: modelData.icon
                    text: modelData.title
                    visible: modelData.available === undefined || modelData.available

                    onClicked: {
                        listView.currentIndex = index
                        listView.forceActiveFocus()
                    }

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.smallSpacing

                        KD.IconTitleSubtitle {
                            Layout.fillWidth: true
                            icon.name: baseDelegate.icon.name
                            title: baseDelegate.text
                            selected: baseDelegate.highlighted || baseDelegate.down
                        }

                        Rectangle {
                            radius: width * 0.5
                            implicitWidth: Kirigami.Units.largeSpacing
                            implicitHeight: Kirigami.Units.largeSpacing
                            visible: kcm.defaultsIndicatorsVisible
                            opacity: !kcm[modelData.defaultnessKey]
                            color: Kirigami.Theme.neutralTextColor
                        }
                    }
                }
            }
        }

        Kirigami.Separator {
            visible: !root.integrated
            Layout.fillHeight: true
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Kirigami.Theme.colorSet: Kirigami.Theme.Window
            Kirigami.Theme.inherit: false
            color: root.integrated ? "transparent" : Kirigami.Theme.backgroundColor

            QQC2.ScrollView {
                id: scrollView
                readonly property Oxygen.FormArtwork artwork: Oxygen.FormArtwork {
                    parent: scrollView
                    anchors.fill: parent
                    metrics: Oxygen.FormMetrics { pageWidth: scrollView.width }
                    opacity: root.overview ? 1 : 0
                    freeHeight: scrollView.availableHeight - scrollView.contentHeight
                    useSideMargin: false
                }
                anchors.fill: parent
                contentWidth: availableWidth
                contentHeight: pageLoader.implicitHeight > 0 ? undefined : availableHeight
                Kirigami.Padding {
                    anchors.fill: parent
                    padding: Kirigami.Units.gridUnit
                    topPadding: root.integrated && pageLoader.implicitHeight > 0
                        ? Math.max(padding, Math.round((scrollView.availableHeight - pageLoader.implicitHeight) / 3))
                        : padding
                    contentItem: Loader {
                        id: pageLoader
                        sourceComponent: root.overview ? overviewPage : detailPage
                        onLoaded: scrollView.contentItem.contentY = 0

                        Component {
                            id: overviewPage
                            Overview {
                                vision: !root.selection || root.title === root.vision
                                keyboard: !root.selection || root.title === root.keyboard
                                pointer: !root.selection || root.title === root.pointer
                                alerts: !root.selection || root.title === root.alerts
                            }
                        }
                        Component {
                            id: detailPage
                            Loader {
                                source: root.integrated ? (root.selection?.pageUrl ?? "") : (listView.currentItem?.modelData?.componentUrl ?? "")
                                onLoaded: scrollView.contentItem.contentY = 0
                            }
                        }
                    }
                }
            }
        }
    }
}
