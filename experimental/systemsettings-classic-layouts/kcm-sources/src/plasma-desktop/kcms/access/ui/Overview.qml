// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import org.kde.kwindowsystem
import "qrc:/oxygen/forms" as Oxygen

Kirigami.FormLayout {
    id: form
    required property bool vision
    required property bool keyboard
    required property bool pointer
    required property bool alerts
    readonly property bool allGroups: vision && keyboard && pointer && alerts
    settingsMetrics: Oxygen.FormMetrics { pageWidth: form.width }
    readonly property var zoom: kcm.zoomMagnifierSettings

    Item {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: i18nc("@title:group", "Common settings")
    }

    QQC2.ComboBox {
        visible: form.vision
        Kirigami.FormData.label: i18nc("@label:listbox", "Zoom:")
        model: [i18n("Disabled"), i18n("Full screen"), i18n("Magnify region")]
        currentIndex: form.zoom.zoom ? 1 : form.zoom.magnifier ? 2 : 0
        onActivated: index => {
            form.zoom.zoom = index === 1;
            form.zoom.magnifier = index === 2;
        }
        KCM.SettingHighlighter { highlight: !form.zoom.zoom }
    }

    QQC2.CheckBox {
        visible: form.vision
        Kirigami.FormData.label: i18nc("@label", "Display:")
        text: i18nc("@option:check", "Invert screen colors")
        checked: kcm.invertSettings.invert
        onToggled: kcm.invertSettings.invert = checked
        KCM.SettingStateBinding {
            configObject: kcm.invertSettings
            settingName: "Invert"
        }
    }

    QQC2.CheckBox {
        visible: form.vision
        Kirigami.FormData.label: i18nc("@label", "Screen reader:")
        enabled: kcm.screenReaderInstalled
        text: enabled ? i18nc("@option:check", "Enable Orca") : i18n("Orca is not installed")
        checked: kcm.screenReaderEnabled
        onToggled: kcm.screenReaderEnabled = checked
        KCM.SettingHighlighter { highlight: !kcm.screenReaderIsDefaults }
    }

    QQC2.CheckBox {
        visible: form.keyboard
        Kirigami.FormData.label: i18nc("@label", "Keyboard:")
        text: i18nc("@option:check", "Enable Sticky Keys")
        checked: kcm.keyboardSettings.stickyKeys
        onToggled: kcm.keyboardSettings.stickyKeys = checked
        KCM.SettingStateBinding {
            configObject: kcm.keyboardSettings
            settingName: "StickyKeys"
        }
    }

    QQC2.CheckBox {
        visible: form.keyboard && !form.allGroups
        text: i18nc("@option:check", "Enable Slow Keys")
        checked: kcm.keyboardFiltersSettings.slowKeys
        onToggled: kcm.keyboardFiltersSettings.slowKeys = checked
        KCM.SettingStateBinding {
            configObject: kcm.keyboardFiltersSettings
            settingName: "SlowKeys"
        }
    }

    QQC2.CheckBox {
        visible: form.keyboard && !form.allGroups
        text: i18nc("@option:check", "Enable Bounce Keys")
        checked: kcm.keyboardFiltersSettings.bounceKeys
        onToggled: kcm.keyboardFiltersSettings.bounceKeys = checked
        KCM.SettingStateBinding {
            configObject: kcm.keyboardFiltersSettings
            settingName: "BounceKeys"
        }
    }

    QQC2.CheckBox {
        visible: form.pointer
        Kirigami.FormData.label: i18nc("@label", "Pointer:")
        text: i18nc("@option:check", "Move the pointer with the numeric keypad")
        checked: kcm.mouseSettings.mouseKeys
        onToggled: kcm.mouseSettings.mouseKeys = checked
        KCM.SettingStateBinding {
            configObject: kcm.mouseSettings
            settingName: "MouseKeys"
        }
    }

    QQC2.CheckBox {
        visible: form.pointer && KWindowSystem.isPlatformWayland
        text: i18nc("@option:check", "Enlarge the pointer when shaken")
        checked: kcm.shakeCursorSettings.shakeCursor
        onToggled: kcm.shakeCursorSettings.shakeCursor = checked
        KCM.SettingStateBinding {
            configObject: kcm.shakeCursorSettings
            settingName: "ShakeCursor"
        }
    }

    QQC2.CheckBox {
        visible: form.pointer && !form.allGroups
        text: i18nc("@option:check", "Click when the pointer remains still")
        checked: kcm.dwellClickerSettings.dwellClicker
        onToggled: kcm.dwellClickerSettings.dwellClicker = checked
        KCM.SettingStateBinding {
            configObject: kcm.dwellClickerSettings
            settingName: "DwellClicker"
        }
    }

    QQC2.CheckBox {
        visible: form.alerts
        Kirigami.FormData.label: i18nc("@label", "Alerts:")
        text: i18nc("@option:check", "Use a visual bell")
        checked: kcm.bellSettings.visibleBell
        onToggled: kcm.bellSettings.visibleBell = checked
        KCM.SettingStateBinding {
            configObject: kcm.bellSettings
            settingName: "VisibleBell"
        }
    }

    QQC2.CheckBox {
        visible: form.alerts && !form.allGroups
        text: i18nc("@option:check", "Use the system bell")
        checked: kcm.bellSettings.systemBell
        onToggled: kcm.bellSettings.systemBell = checked
        KCM.SettingStateBinding {
            configObject: kcm.bellSettings
            settingName: "SystemBell"
        }
    }
}
