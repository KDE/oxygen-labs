/*
    SPDX-FileCopyrightText: 2026 Tobias Ozór <tobiasozor@outlook.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kde.plasma.kcm.kwinoptions

import "qrc:/oxygen/forms" as Oxygen

Oxygen.SettingsForm {
    id: root

    header: Kirigami.NavigationTabBar {
        Kirigami.Theme.colorSet: Kirigami.Theme.Window

        actions: [
            Kirigami.Action {
                icon.name: "window-focus"
                text: i18nd("kcmkwm", "&Focus")
                checked: stackLayout.currentIndex === 0
                onTriggered: stackLayout.currentIndex = 0
            },
            Kirigami.Action {
                icon.name: "system-run-symbolic"
                text: i18nd("kcmkwm", "Titlebar A&ctions")
                checked: stackLayout.currentIndex === 1
                onTriggered: stackLayout.currentIndex = 1
            },
            Kirigami.Action {
                icon.name: "system-run-symbolic"
                text: i18nd("kcmkwm", "W&indow Actions")
                checked: stackLayout.currentIndex === 2
                onTriggered: stackLayout.currentIndex = 2
            },
            Kirigami.Action {
                icon.name: "preferences-system-windows-move-symbolic"
                text: i18nd("kcmkwm", "Mo&vement & Placement")
                checked: stackLayout.currentIndex === 3
                onTriggered: stackLayout.currentIndex = 3
            },
        ]
    }

    Item {
        // A StackLayout normally reports the height of its tallest tab.
        implicitHeight: stackLayout.children[stackLayout.currentIndex]?.implicitHeight ?? 0

        StackLayout {
            id: stackLayout
            anchors.fill: parent

            Focus { settingsMetrics: root.formMetrics }
            TitlebarActions { settingsMetrics: root.formMetrics }
            WindowActions { settingsMetrics: root.formMetrics }
            MovementAndPlacement { settingsMetrics: root.formMetrics }
        }
    }
}
