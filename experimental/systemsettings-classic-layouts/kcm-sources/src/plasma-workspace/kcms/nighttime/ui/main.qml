/*
    SPDX-FileCopyrightText: 2025 Vlad Zahorodnii <vlad.zahorodnii@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtPositioning
import QtQuick
import "qrc:/oxygen/forms" as Oxygen
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import org.kde.private.kcms.nighttime as Private

Oxygen.SettingsForm {
    id: root

    // The local stack instantiates off-screen pages speculatively. Never
    // start a location provider just by scrolling past another module.
    readonly property var previewCoordinate: kcm.settings.automaticLocation
        ? QtPositioning.coordinate(0, 0)
        : QtPositioning.coordinate(kcm.settings.manualLatitude, kcm.settings.manualLongitude)

    Kirigami.Form {
        settingsMetrics: root.formMetrics
        Kirigami.FormGroup {
            title: root.formMetrics.stackPreview ? i18nc("@title:group", "Schedule") : i18nc("@title:group", "Day-Night Cycle")

            Kirigami.FormEntry {
                contentItem: QQC2.Label {
                    Layout.fillWidth: true
                    text: i18nc("@info", "Time-based features such as Night Light and dynamic wallpapers can be synchronized with the day-night cycle. Choose your preferred cycle here.")
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                }
            }

            Kirigami.FormEntry {
                contentItem: SunPath {
                    Layout.fillWidth: true
                    schedule: schedulePreview
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.ComboBox {
                    id: sourceComboBox
                    Kirigami.FormData.label: i18nc("@label:listbox part of a sentence: 'Determine sunrise and sunset times [based on]'", "Determine sunrise and sunset times:")
                    currentIndex: kcm.settings.source
                    textRole: "text"
                    valueRole: "value"
                    model: [
                        { value: Private.NightTimeSettings.Location, text: i18nc("@item:inlistbox part of a sentence: 'Determine sunrise and sunset times'", "Based on device's location") },
                        { value: Private.NightTimeSettings.Times, text: i18nc("@item:inlistbox part of a sentence: 'Determine sunrise and sunset times'", "Using custom times") }
                    ]
                    onActivated: kcm.settings.source = currentValue;

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "source"
                    }
                }
            }

            Kirigami.FormEntry {
                visible: kcm.settings.source === Private.NightTimeSettings.Times
                contentItem: TimeField {
                    Layout.maximumWidth: isAmPm ? root.formMetrics.threeColumns : root.formMetrics.mediumWidth
                    id: sunriseStartTimeField
                    Kirigami.FormData.label: i18nc("@label", "Sunrise:")
                    value: kcm.settings.sunriseStart
                    onActivated: (value) => {
                        kcm.settings.sunriseStart = Private.DarkLightScheduleValidator.validate(value, kcm.settings.sunsetStart, kcm.settings.transitionDuration);
                    }

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "sunriseStart"
                    }
                }
            }

            Kirigami.FormEntry {
                visible: kcm.settings.source === Private.NightTimeSettings.Times
                contentItem: TimeField {
                    Layout.maximumWidth: isAmPm ? root.formMetrics.threeColumns : root.formMetrics.mediumWidth
                    id: sunsetStartTimeField
                    Kirigami.FormData.label: i18nc("@label", "Sunset:")
                    value: kcm.settings.sunsetStart
                    onActivated: (value) => {
                        kcm.settings.sunsetStart = Private.DarkLightScheduleValidator.validate(value, kcm.settings.sunriseStart, kcm.settings.transitionDuration);
                    }

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "sunsetStart"
                    }
                }
            }

            Kirigami.FormEntry {
                visible: kcm.settings.source === Private.NightTimeSettings.Times
                contentItem: QQC2.SpinBox {
                    Kirigami.FormData.label: i18nc("@label:spinbox", "Transition duration:")
                    from: 60
                    to: 36000
                    stepSize: 300
                    value: kcm.settings.transitionDuration
                    textFromValue: (value, locale) => i18ncp("@item:valuesuffix transition duration", "%1 minute", "%1 minutes", Math.round(value / 60))
                    valueFromText: (text, locale) => parseInt(text) * 60
                    onValueModified: {
                        kcm.settings.sunsetStart = Private.DarkLightScheduleValidator.validate(kcm.settings.sunsetStart, kcm.settings.sunriseStart, value);
                        kcm.settings.transitionDuration = value;
                    }

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "transitionDuration"
                    }
                }
            }
        }

        Kirigami.FormGroup {
            title: i18nc("@title:group", "Location")
            visible: kcm.settings.source === Private.NightTimeSettings.Location

            Kirigami.FormEntry {
                subtitle: kcm.settings.automaticLocation
                    ? i18nc("@info", "This preview uses a sample location at 0°, 0°. It does not request your device’s location.") : ""
                contentItem: QQC2.RadioButton {
                    QQC2.ButtonGroup.group: locationGroup
                    text: i18nc("@option:radio", "Automatically detect location")
                    checked: kcm.settings.automaticLocation
                    onToggled: kcm.settings.automaticLocation = true;

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "automaticLocation"
                    }
                    QQC2.ButtonGroup { id: locationGroup }
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.RadioButton {
                    id: manualLocationButton
                    QQC2.ButtonGroup.group: locationGroup
                    text: i18nc("@option:radio", "Use manual location")
                    checked: !kcm.settings.automaticLocation
                    onToggled: kcm.settings.automaticLocation = false;

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "automaticLocation"
                    }
                }
            }

            Kirigami.FormEntry {
                title: i18nc("@label", "Latitude:")
                contentItem: NumberField {
                    Layout.maximumWidth: root.formMetrics.mediumWidth
                    from: -90
                    to: 90
                    value: kcm.settings.manualLatitude
                    onValueEdited: (value) => kcm.settings.manualLatitude = value;

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "manualLatitude"
                        extraEnabledConditions: manualLocationButton.checked
                    }
                }
            }

            Kirigami.FormEntry {
                title: i18nc("@label", "Longitude:")
                contentItem: NumberField {
                    Layout.maximumWidth: root.formMetrics.mediumWidth
                    from: -180
                    to: 180
                    value: kcm.settings.manualLongitude
                    onValueEdited: (value) => kcm.settings.manualLongitude = value;

                    KCM.SettingStateBinding {
                        configObject: kcm.settings
                        settingName: "manualLongitude"
                        extraEnabledConditions: manualLocationButton.checked
                    }
                }
            }

            Kirigami.FormEntry {
                contentItem: WorldMap {
                    Layout.fillWidth: true
                    latitude: root.previewCoordinate.latitude
                    longitude: root.previewCoordinate.longitude
                    onAccepted: (latitude, longitude) => {
                        kcm.settings.manualLatitude = latitude;
                        kcm.settings.manualLongitude = longitude;
                        kcm.settings.automaticLocation = false;
                    }
                }
            }
        }
    }

    Private.DarkLightSchedulePreview {
        id: schedulePreview
        coordinate: kcm.settings.source === Private.NightTimeSettings.Location ? root.previewCoordinate : undefined
        sunsetStart: kcm.settings.sunsetStart
        sunriseStart: kcm.settings.sunriseStart
        transitionDuration: kcm.settings.transitionDuration
    }
}
