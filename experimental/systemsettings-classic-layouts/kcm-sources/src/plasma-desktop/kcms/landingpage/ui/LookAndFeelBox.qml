/*
    SPDX-FileCopyrightText: 2025 Vlad Zahorodnii <vlad.zahorodnii@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.landingpage.kcm

Column {
    id: root

    required property ButtonGroup group
    property string packageId
    property int variant

    property alias checked: button.checked
    property alias popupEnabled: indicator.visible
    property alias preview: button.contentItem
    property string text: metaData.name

    readonly property alias previewImage: previewImage
    readonly property int implicitButtonHeight: Kirigami.Units.gridUnit * 5
    readonly property int implicitButtonWidth: implicitButtonHeight * 1.6
    readonly property alias hovered: button.hovered

    signal toggled()
    signal accepted(id: string)

    Layout.alignment: Qt.AlignTop
    Layout.fillWidth: true
    Layout.minimumWidth: 0
    Layout.preferredWidth: implicitButtonWidth
    Layout.maximumWidth: implicitButtonWidth
    spacing: Kirigami.Units.smallSpacing

    Button {
        id: button

        Accessible.name: root.text
        width: root.width
        implicitWidth: root.implicitButtonWidth
        implicitHeight: Math.round(width / 1.6)

        ButtonGroup.group: root.group
        checkable: true

        padding: Kirigami.Units.mediumSpacing

        onToggled: root.toggled()

        contentItem: Image {
            id: previewImage
            sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
            source: metaData.preview
            layer.enabled: true
        }
    }

    RowLayout {
        width: root.width
        spacing: 0
        Label {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.minimumHeight: Kirigami.Units.iconSizes.medium
            text: root.text
            textFormat: Text.PlainText
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.Wrap
            font.bold: button.checked
        }

        ToolButton {
            id: indicator
            text: i18nc("@action:button", "Change global theme")
            icon.name: "go-down-symbolic"
            icon.width: Kirigami.Units.iconSizes.small
            icon.height: icon.width
            display: AbstractButton.IconOnly
            Accessible.role: Accessible.ButtonMenu
            property Popup popup

            onClicked: {
                if (popup) {
                    popup.close();
                } else {
                    popup = popupComponent.createObject(root)
                    popup.open();
                }
            }
        }
    }

    Component {
        id: popupComponent

        Popup {
            id: popup
            y: root.height
            margins: Kirigami.Units.smallSpacing
            implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding, Kirigami.Units.gridUnit * 40, root.Window.height - Kirigami.Units.gridUnit * 10)

            focus: true
            popupType: Popup.Item
            padding: 1
            clip: false
            modal: true

            contentItem: ScrollView {
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                contentWidth: listView.implicitWidth
                contentHeight: listView.implicitHeight
                focus: true
                clip: true

                bottomPadding: leftPadding > 0 ? leftPadding : Kirigami.Units.mediumSpacing

                ListView {
                    id: listView
                    Accessible.role: Accessible.List // TODO: remove once Qt sets this automatically
                    Accessible.name: i18nc("@label accessible", "Global theme")
                    focus: true
                    implicitWidth: root.implicitButtonWidth
                    implicitHeight: contentHeight

                    // Note: Make sure this model is not part of the direct instantiation of the main
                    // page, to avoid doing a lot of potentially unnecessary lookup of LookAndFeel
                    // data from disk. In this case, this popup is dynamically created so we only
                    // load data when the popup is visible.
                    model: LookAndFeelModel {
                        variant: root.variant
                    }

                    delegate: ItemDelegate {
                        id: delegate

                        required property string packageId
                        required property string preview
                        required property string name

                        text: name

                        width: ListView.view.width

                        contentItem: Column {
                            Layout.alignment: Qt.AlignTop
    Layout.fillWidth: true
    Layout.minimumWidth: 0
    Layout.preferredWidth: implicitButtonWidth
    Layout.maximumWidth: implicitButtonWidth
    spacing: Kirigami.Units.smallSpacing

                            Image {
                                width: parent.width
                                height: width / 1.6
                                source: delegate.preview
                            }

                            Label {
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                text: delegate.text
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                            }
                        }

                        onClicked: {
                            root.accepted(delegate.packageId);
                            popup.close();
                        }
                    }
                }
            }

            onAboutToShow: {
                listView.currentIndex = listView.model.indexOf(root.packageId);
            }

            onClosed: {
                if (indicator.popup) {
                    indicator.popup.destroy()
                    indicator.popup = null
                }
            }
        }
    }

    LookAndFeelMetaData {
        id: metaData
        packageId: root.packageId
    }
}
