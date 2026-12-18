/*
 *  SPDX-FileCopyrightText: 2025 Marco Martin <mart@kde.org>
 *
 *  SPDX-License-Identifier: LGPL-2.0-or-later
 */

import QtQuick
import "qrc:/oxygen/forms" as Oxygen
import QtQuick.Layouts
import QtQuick.Controls as QQC
import QtQuick.Templates as T
import org.kde.kirigami.platform as Platform
import org.kde.kirigami.primitives as Primitives
import org.kde.kirigami.layouts as KirigamiLayouts
import org.kde.kirigami.forms.private.templates as FT

FT.FormEntry {
    id: root
    // A dependent option starts below the caption of its parent.
    property T.AbstractButton parentOption: null
    readonly property real optionIndent: settingsMetrics?.optionIndent(parentOption) ?? 0
    readonly property QtObject settingsMetrics: mainLayout.formLayout?.settingsMetrics ?? null

    implicitWidth: Math.max(contentItemWrapper.implicitWidth +  Platform.Units.largeSpacing * 2, Platform.Units.gridUnit * 20 +  Platform.Units.largeSpacing * 2)
    implicitHeight: root.settingsMetrics && label.visible ? Math.max(label.implicitHeight, mainLayout.implicitHeight) : mainLayout.implicitHeight

    Layout.fillWidth: true

    //Internal: never rely on this
    readonly property real __textLabelWidth: root.fullWidth ? 0 : label.implicitWidth

    QQC.Label {
        id: label
        anchors {
            top: parent.top
            right: mainLayout.left
            rightMargin: root.settingsMetrics?.columnGap ?? Platform.Units.largeSpacing
            topMargin: {
                const buddy = root.contentItem?.KirigamiLayouts.FormData.buddyFor;
                if (!buddy || !root.contentItem?.parent) return 0;
                const y = root.contentItem.parent.y + buddy.y + layout.y + (buddy.height - label.height) / 2;
                return root.settingsMetrics ? Math.max(0, y) : y;
            }
        }
        width: root.settingsMetrics ? root.settingsMetrics.labelWidth : implicitWidth
        horizontalAlignment: root.settingsMetrics ? Text.AlignRight : Text.AlignLeft
        wrapMode: root.settingsMetrics ? Text.Wrap : Text.NoWrap
        visible: text.length > 0 && (!mainLayout.formLayout?.__collapsed ?? true) && !root.fullWidth
        Primitives.MnemonicData.enabled: {
                const buddy = root.contentItem?.KirigamiLayouts.FormData.buddyFor as Item;
                if (buddy && buddy.enabled && buddy.visible && buddy.activeFocusOnTab) {
                    // Only set mnemonic if the buddy doesn't already have one.
                    const buddyMnemonic = buddy.Primitives.MnemonicData;
                    return !buddyMnemonic.label || !buddyMnemonic.enabled;
                } else {
                    return false;
                }
            }
        Primitives.MnemonicData.controlType: Primitives.MnemonicData.FormLabel
        Primitives.MnemonicData.label: root.title
        text: Primitives.MnemonicData.richTextLabel
        Accessible.name: Primitives.MnemonicData.plainTextLabel
        // We should use this instead of the binding but this makes qt crash due to QTBUG-146127
        // Accessible.labelFor: visible ? root.contentItem : null
        Shortcut {
            sequence: label.Primitives.MnemonicData.sequence
            onActivated: {
                const buddy = root.contentItem?.KirigamiLayouts.FormData.buddyFor;
                if (!buddy) {
                    return;
                }
                buddy.forceActiveFocus(Qt.ShortcutFocusReason);

                if (buddy instanceof T.AbstractButton) {
                    buddy.animateClick();
                } else if (buddy instanceof T.ComboBox) {
                    buddy.popup.open();
                }
            }
        }
        TapHandler {
            onTapped: {
                if (!root.clickEnabled) {
                    return;
                }
                const buddy = root.contentItem?.KirigamiLayouts.FormData.buddyFor;
                if (!buddy) {
                    return;
                }
                buddy.forceActiveFocus(Qt.ShortcutFocusReason);
                root.clicked();
            }
        }
    }

    // Replace with Accessible.labelFor once QTBUG-146127 is fixed
    Binding {
        target: root.contentItem?.Accessible ?? null
        property: "labelledBy"
        value: label.visible ? label : titleLabel
    }

    RowLayout {
        id: mainLayout
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            bottom: parent.bottom
            rightMargin: root.settingsMetrics && !root.fullWidth
                ? Math.max(0, root.width - root.settingsMetrics.controlOffset - root.settingsMetrics.fieldSpace) : 0
            leftMargin: root.settingsMetrics ? (root.fullWidth ? 0 : root.settingsMetrics.controlOffset)
                                             : !mainLayout.formLayout || mainLayout.formLayout.__collapsed || root.fullWidth || !formGroup ? padding : formGroup.__assignedWidthForLabels + Platform.Units.largeSpacing * 2
        }

        spacing: root.settingsMetrics?.fieldGap ?? Platform.Units.smallSpacing

        readonly property Form formLayout: {
            let candidate = root.parent;
            if (!candidate) {
                return null;
            }
            while (candidate) {
                if (candidate instanceof Form) {
                    return candidate as Form;
                }
                candidate = candidate.parent
            }
            console.warn("Warning: FormEntry not inside a Form")
            return null
        }
        readonly property Item formGroup: {
            let candidate = root.parent;
            if (!candidate) {
                return null;
            }
            while (candidate) {
                if (candidate instanceof FormGroup) {
                    return candidate;
                }
                candidate = candidate.parent
            }
            console.warn("Warning: FormEntry not inside a FormGroup")
            return null
        }



        RowLayout {
            id: leadingItems
            visible: children.length > 0
            spacing: parent.spacing
            children: root.leadingItems
        }
        ColumnLayout {
            id: layout
            Layout.leftMargin: root.optionIndent
            spacing: parent.spacing
            Layout.fillWidth: true
            Layout.minimumWidth: contentItemWrapper.Layout.minimumWidth
            Layout.preferredWidth: contentItemWrapper.implicitWidth
            Layout.maximumWidth: sizing.field ? Infinity : contentItemWrapper.Layout.maximumWidth

            Binding {
                readonly property bool firstEntry: root.parent?.children[0] === root
                when: firstEntry
                titleLabel.topPadding: 0
            }

            QQC.Label {
                id: titleLabel
                wrapMode: Text.Wrap
                Layout.fillWidth: true
                topPadding: Platform.Units.largeSpacing
                visible: ((mainLayout.formLayout?.__collapsed ?? true) || root.fullWidth) && text.length > 0
                text: label.Primitives.MnemonicData.richTextLabel
            }

            RowLayout {
                id: contentItemAndTrailingLayout
                // Recheck the height when a caption reflows into its final width.
                Layout.preferredHeight: sizing.sharedAction && sizing.caption
                    ? Math.max(contentItemWrapper.implicitHeight, trailingItems.implicitHeight) : -1
                Layout.fillWidth: true
                spacing: parent.spacing
                Oxygen.FieldSizing {
                    id: sizing
                    metrics: root.fullWidth ? null : root.settingsMetrics
                    control: root.contentItem
                    hasAction: root.trailingItems.length > 0
                    actionSpace: {
                        const slot = sharedAction && root.trailingItems.length === 1
                            ? root.trailingItems[0].implicitWidth : trailingItems.implicitWidth;
                        return root.optionIndent + (slot > 0 ? Math.ceil(slot) + trailingItems.spacing : 0);
                    }
                }
                QQC.Control {
                    id: contentItemWrapper

                    leftPadding: 0
                    rightPadding: 0
                    topPadding: 0
                    bottomPadding: 0

                    spacing: parent.spacing // Ensure that `contentItem.parent.spacing` works
                    implicitWidth: sizing.preferred > 0 ? sizing.preferred
                        : contentItem?.Layout.preferredWidth > 0 ? (contentItem?.Layout.preferredWidth ?? 0) : (contentItem?.implicitWidth ?? 0)
                    Layout.fillWidth: sizing.preferred > 0 || sizing.wrap || (contentItem?.Layout.fillWidth ?? false)
                    Layout.minimumWidth: contentItem?.Layout.minimumWidth ?? -1
                    Layout.maximumWidth: sizing.field ? sizing.maximum : contentItem?.Layout.maximumWidth ?? -1
                    contentItem: root.contentItem
                }

                RowLayout {
                    id: trailingItems
                    Layout.fillHeight: true
                    Layout.maximumHeight: Infinity

                    Layout.minimumWidth: implicitWidth
                    visible: children.length > 0
                    spacing: parent.spacing
                    children: root.trailingItems
                }
            }

            QQC.Label {
                Layout.fillWidth: true
                font: Platform.Theme.smallFont
                wrapMode: Text.WordWrap
                elide: Text.ElideRight
                visible: text.length > 0
                text: root.subtitle
                readonly property Item buddy: root.contentItem?.KirigamiLayouts.FormData.buddyFor ?? null
                readonly property real captionInset: root.settingsMetrics && (buddy instanceof T.CheckBox || buddy instanceof T.RadioButton)
                    ? root.settingsMetrics.captionInset(buddy) : (buddy?.indicator?.width ?? 0) + (buddy?.spacing ?? 0)
                leftPadding: contentItemWrapper.mirrored ? padding : captionInset
                rightPadding: contentItemWrapper.mirrored ? captionInset : padding
                onLinkActivated: (link) => Qt.openUrlExternally(link)
                HoverHandler {
                    cursorShape: parent.hoveredLink.length > 0 ? Qt.PointingHandCursor : Qt.ArrowCursor
                }
            }
        }
    }
}
