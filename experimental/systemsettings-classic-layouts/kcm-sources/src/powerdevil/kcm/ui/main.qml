/*
 *  SPDX-FileCopyrightText: 2023 Jakob Petsovits <jpetso@petsovits.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

import QtQuick
import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

import "qrc:/oxygen/forms" as Oxygen

Oxygen.SettingsForm {
    id: root

    KCM.ConfigModule.buttons: KCM.ConfigModule.Default | KCM.ConfigModule.Apply | KCM.ConfigModule.Help

    actions: Kirigami.Action {
        text: i18nc("@action:button", "Configure Advanced &Settings…")
        icon.name: "settings-configure"
        enabled: kcm.powerManagementServiceRegistered
        displayHint: Kirigami.DisplayHint.KeepVisible
        onTriggered: { kcm.push("GlobalConfig.qml"); }
    }

    implicitWidth: Kirigami.Units.gridUnit * 30
    implicitHeight: Kirigami.Units.gridUnit * 35

    header: Kirigami.NavigationTabBar {
        id: profileTabBar

        visible: kcm.powerManagementServiceRegistered && kcm.supportsBatteryProfiles

        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window

        property var selectedProfile: kcm.currentProfile || "AC"
        property bool allowAutoSwitchProfile: true // by binding to kcm.currentProfile

        readonly property var profileInfo: ({
            "AC": { label: i18n("On AC Power"), icon: "battery-full-charging"},
            "Battery": {label: i18n("On Battery"), icon: "battery-good"},
            "LowBattery": {label: i18n("On Low Battery"), icon: "battery-low"},
        })

        function setProfileAndStopAutoSwitch(profile) {
            allowAutoSwitchProfile = false;
            selectedProfile = profile; // breaks the binding
        }
        function stopAutoSwitchProfileOnInit() {
            if (allowAutoSwitchProfile && kcm.currentProfile) {
                setProfileAndStopAutoSwitch(kcm.currentProfile);
            }
        }
        // kcm takes a while to set currentProfile, either before or after Component.onCompleted
        Component.onCompleted: { profileTabBar.stopAutoSwitchProfileOnInit(); }
        Connections {
            target: kcm
            function onCurrentProfileChanged() { profileTabBar.stopAutoSwitchProfileOnInit(); }
        }

        actions: [ // can't use Repeater here, because Action is not an Item
            Kirigami.Action {
                readonly property string profileId: "AC"
                text: profileTabBar.profileInfo[profileId].label
                icon.name: profileTabBar.profileInfo[profileId].icon
                checked: profileTabBar.selectedProfile == profileId
                onTriggered: { profileTabBar.setProfileAndStopAutoSwitch(profileId); }
            },
            Kirigami.Action {
                readonly property string profileId: "Battery"
                text: profileTabBar.profileInfo[profileId].label
                icon.name: profileTabBar.profileInfo[profileId].icon
                checked: profileTabBar.selectedProfile == profileId
                onTriggered: { profileTabBar.setProfileAndStopAutoSwitch(profileId); }
            },
            Kirigami.Action {
                readonly property string profileId: "LowBattery"
                text: profileTabBar.profileInfo[profileId].label
                icon.name: profileTabBar.profileInfo[profileId].icon
                checked: profileTabBar.selectedProfile == profileId
                onTriggered: { profileTabBar.setProfileAndStopAutoSwitch(profileId); }
            }
        ]
    }

    Item {
        implicitHeight: kcm.powerManagementServiceRegistered ? profileConfig.implicitHeight : errorMessage.implicitHeight

        Kirigami.PlaceholderMessage {
            id: errorMessage
            anchors.centerIn: parent
            width: parent.width - (Kirigami.Units.largeSpacing * 4)
            visible: !kcm.powerManagementServiceRegistered
            icon.name: "dialog-error"
            text: i18nc("@text:placeholdermessage", "Power Management settings could not be loaded")
            explanation: kcm.powerManagementServiceErrorReason
        }

        MouseArea {
            anchors.fill: parent
            onClicked: profileConfig.forceActiveFocus()
        }

        ProfileConfig {
            id: profileConfig
            visible: kcm.powerManagementServiceRegistered
            settingsMetrics: root.formMetrics
            profileId: profileTabBar.selectedProfile
            profileLabel: profileTabBar.profileInfo[profileTabBar.selectedProfile].label
            width: parent.width
        }
    }
}
