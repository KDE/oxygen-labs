// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import org.kde.kwindowsystem
import "qrc:/oxygen/forms" as Oxygen

Kirigami.FormLayout {
    id: form
    settingsMetrics: Oxygen.FormMetrics { pageWidth: form.width }
    readonly property var zoom: kcm.zoomMagnifierSettings

    QQC2.ComboBox {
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
        Kirigami.FormData.label: i18nc("@label", "Screen reader:")
        enabled: kcm.screenReaderInstalled
        text: enabled ? i18nc("@option:check", "Enable Orca") : i18n("Orca is not installed")
        checked: kcm.screenReaderEnabled
        onToggled: kcm.screenReaderEnabled = checked
        KCM.SettingHighlighter { highlight: !kcm.screenReaderIsDefaults }
    }

    QQC2.CheckBox {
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
        visible: KWindowSystem.isPlatformWayland
        text: i18nc("@option:check", "Enlarge the pointer when shaken")
        checked: kcm.shakeCursorSettings.shakeCursor
        onToggled: kcm.shakeCursorSettings.shakeCursor = checked
        KCM.SettingStateBinding {
            configObject: kcm.shakeCursorSettings
            settingName: "ShakeCursor"
        }
    }

    QQC2.CheckBox {
        Kirigami.FormData.label: i18nc("@label", "Alerts:")
        text: i18nc("@option:check", "Use a visual bell")
        checked: kcm.bellSettings.visibleBell
        onToggled: kcm.bellSettings.visibleBell = checked
        KCM.SettingStateBinding {
            configObject: kcm.bellSettings
            settingName: "VisibleBell"
        }
    }
}
