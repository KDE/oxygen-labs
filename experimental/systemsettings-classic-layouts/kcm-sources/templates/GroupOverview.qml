// SPDX-License-Identifier: GPL-2.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC
import QtQuick.Dialogs as Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page
    required property list<var> rows
    required property string groupIcon

    background: null
    leftPadding: metrics.inset
    rightPadding: metrics.inset
    topPadding: metrics.columnGap
    bottomPadding: metrics.columnGap
    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true

    FormMetrics {
        id: metrics
        pageWidth: page.width
    }
    FormArtwork {
        parent: page
        anchors.fill: parent
        metrics: metrics
        iconName: page.groupIcon
        freeHeight: page.height - block.y - block.height
    }

    Item {
        implicitHeight: Math.max(block.implicitHeight, page.availableHeight)

        Column {
            id: block
            width: parent.width
            y: Math.max(0, Math.floor((parent.height - height) / 3))
            spacing: metrics.rowGap

            FormHeading {
                width: parent.width
                text: i18nc("@title:group", "Common settings")
                sectionMetrics: metrics
                level: 3
                type: Kirigami.Heading.Primary
            }

            Kirigami.FormLayout {
                id: form
                width: parent.width
                // The installed Kirigami form also works without the local templates.
                Component.onCompleted: {
                    if ("settingsMetrics" in form)
                        form.settingsMetrics = metrics;
                }

                Repeater {
                    model: page.rows
                    delegate: Loader {
                        id: editor
                        required property var modelData
                        readonly property QtObject field: modelData.field ?? null
                        readonly property string kind: modelData.kind
                        Kirigami.FormData.label: modelData.label
                        Kirigami.FormData.buddyFor: item
                        enabled: field?.available ?? true
                        visible: kind !== "time" || modelData.source?.value === 1
                        Layout.preferredWidth: {
                            switch (kind) {
                            case "action":
                            case "font": return metrics.threeColumns;
                            case "choice": return metrics.mediumWidth;
                            case "number": return metrics.smallWidth;
                            case "time": return item?.isAmPm ? metrics.threeColumns : metrics.mediumWidth;
                            default: return metrics.largeWidth;
                            }
                        }
                        Layout.maximumWidth: metrics.fieldSpace
                        sourceComponent: {
                            switch (kind) {
                            case "action": return shortcut;
                            case "check": return toggle;
                            case "choice": return choices;
                            case "font": return fontButton;
                            case "number": return number;
                            case "speed": return speed;
                            case "time": return time;
                            default: return info;
                            }
                        }

                        Component {
                            id: shortcut
                            QQC.Button {
                                text: editor.modelData.text
                                onClicked: editor.modelData.action.trigger()
                            }
                        }
                        Component {
                            id: info
                            QQC.Label {
                                text: editor.modelData.text
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                            }
                        }
                        Component {
                            id: toggle
                            QQC.CheckBox {
                                text: editor.modelData.text
                                checked: editor.field?.value ?? false
                                onToggled: editor.field.value = checked
                            }
                        }
                        Component {
                            id: choices
                            QQC.ComboBox {
                                id: combo
                                model: editor.modelData.labels
                                readonly property var values: editor.modelData.values
                                currentIndex: values.length ? values.indexOf(editor.field?.value) : editor.field?.value ?? -1
                                displayText: currentIndex < 0 ? i18n("Choose…") : currentText
                                onActivated: index => editor.field.value = values.length ? values[index] : index
                                delegate: QQC.ItemDelegate {
                                    required property int index
                                    width: combo.popup.availableWidth
                                    text: combo.textAt(index)
                                    icon.name: editor.modelData.icons[index] ?? ""
                                    highlighted: combo.highlightedIndex === index
                                }
                            }
                        }
                        Component {
                            id: speed
                            QQC.Slider {
                                from: -1
                                to: 1
                                stepSize: 0.01
                                value: editor.field?.value ?? 0
                                onMoved: editor.field.value = value
                            }
                        }
                        Component {
                            id: number
                            QQC.SpinBox {
                                from: editor.modelData.minimum
                                to: editor.modelData.maximum
                                stepSize: editor.modelData.step ?? 1
                                value: editor.field?.value ?? from
                                textFromValue: (n, locale) => n === from && editor.modelData.special
                                    ? editor.modelData.special : n.toLocaleString(locale, "f", 0) + (editor.modelData.suffix ?? "")
                                onValueModified: editor.field.value = value
                            }
                        }
                        Component {
                            id: time
                            TimeField {
                                value: editor.field?.value ?? new Date()
                                onActivated: date => editor.field.value = date
                            }
                        }
                        Component {
                            id: fontButton
                            QQC.Button {
                                readonly property font selected: editor.field?.value ?? font
                                text: i18n("%1, %2 pt", selected.family, selected.pointSize.toLocaleString(Qt.locale(), "g", 4))
                                onClicked: {
                                    chooser.selectedFont = selected;
                                    chooser.open();
                                }
                                Dialogs.FontDialog {
                                    id: chooser
                                    title: i18n("Choose Font")
                                    options: editor.modelData.fixed ? Dialogs.FontDialog.MonospacedFonts : 0
                                    onAccepted: {
                                        if (selectedFont.pointSize < 4)
                                            selectedFont.pointSize = 4;
                                        editor.field.value = selectedFont;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
