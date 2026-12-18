/*
    SPDX-FileCopyrightText: 2013 Marco Martin <mart@kde.org>
    SPDX-FileCopyrightText: 2014 Kai Uwe Broulik <kde@privat.broulik.de>
    SPDX-FileCopyrightText: 2019 David Redondo <kde@david-redondo.de>
    SPDX-FileCopyrightText: 2023 Méven Car <meven@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQml

import org.kde.newstuff as NewStuff
import org.kde.kirigami as Kirigami

import org.kde.kcmutils as KCM

import org.kde.plasma.kcm.wallpaper
import org.kde.plasma.configuration

// Not using AbstractKCM because we're not using any of it features, not even one
Kirigami.ScrollablePage {
    id: appearanceRoot

    title: i18nc("@title:window", "Wallpaper")

    signal configurationChanged

    property alias parentLayout: parentLayout

    readonly property bool contentReady: main.currentItem !== null && !!kcm.configuration

    implicitWidth: Kirigami.Units.gridUnit * 15
    implicitHeight: Kirigami.Units.gridUnit * 30

    padding: 0

    actions: [
        Kirigami.Action {
            id: allScreensAction
            text: i18nc("@option:check Set the wallpaper for all screens", "Set for all screens")
            visible: appearanceRoot.contentReady && kcm.screens.length > 1
            checkable: true
            checked: kcm.allScreens
            onTriggered: kcm.allScreens = checked
            displayComponent: QQC2.Switch {
                text: allScreensAction.text
                checked: allScreensAction.checked
                visible: allScreensAction.visible
                onToggled: allScreensAction.trigger()
            }
        }
    ]

    function onConfigurationChanged() {
        if (!appearanceRoot.contentReady) {
            return;
        }
        kcm.configuration.keys().forEach(key => {
            const cfgKey = "cfg_" + key;
            if (main.currentItem[cfgKey] !== undefined) {
                kcm.configuration[key] = main.currentItem[cfgKey]
            }
        })
    }

    ColumnLayout {

        height: Math.max(implicitHeight, appearanceRoot.availableHeight)
        width: appearanceRoot.availableWidth

        spacing: 0

        // Keep the screen selector usable even if one desktop is unavailable.
        ScreenView {
            visible: !kcm.allScreens && kcm.screens.length > 1

            Layout.fillWidth: true
            implicitHeight: Kirigami.Units.gridUnit * 10

            outputs: kcm.screens
            selectedScreen: kcm.selectedScreen

            onScreenSelected: (screenName) => { kcm.setSelectedScreen(screenName) }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            implicitHeight: unavailable.implicitHeight
            visible: !appearanceRoot.contentReady

            // Allow time for the activity service and plugin to start.
            Timer {
                id: loadingDelay
                interval: 1500
                running: !appearanceRoot.contentReady
            }
            Kirigami.PlaceholderMessage {
                id: unavailable
                anchors.centerIn: parent
                width: Math.max(0, parent.width - 4 * Kirigami.Units.gridUnit)
                visible: !loadingDelay.running
                text: i18nc("@info:placeholder", "Wallpaper settings are unavailable")
                explanation: i18nc("@info:placeholder", "Check that the current desktop activity and screen are available.")
            }
        }

        Kirigami.FormLayout {
            id: parentLayout // needed for twinFormLayouts to work in wallpaper plugins
            visible: appearanceRoot.contentReady
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing

            RowLayout {
                Layout.fillWidth: true
                Kirigami.FormData.label: i18nc("@label:listbox", "Wallpaper type:")
                Kirigami.FormData.buddyFor: wallpaperComboBox

                QQC2.ComboBox {
                    id: wallpaperComboBox
                    model: kcm.wallpaperConfigModel
                    textRole: "name"
                    valueRole: "pluginName"
                    onActivated: {
                        kcm.currentWallpaper = currentValue
                    }

                    KCM.SettingHighlighter {
                        highlight: kcm.currentWallpaper !== "org.kde.image"
                    }
                }
                NewStuff.Button {
                    configFile: "wallpaperplugin.knsrc"
                    text: i18nc("@action:button", "Get New Plugins…")
                    visibleWhenDisabled: true // don't hide on disabled
                    Layout.preferredHeight: wallpaperComboBox.height
                }
            }
        }

        Item {
            id: emptyConfig
        }

        QQC2.StackView {
            id: main
            visible: appearanceRoot.contentReady
            implicitHeight: main.empty ? 0 : (currentItem?.implicitHeight ?? 0)

            Layout.fillHeight: true;
            Layout.fillWidth: true;

            property string sourceFile: "tbd"

            onSourceFileChanged: loadSourceFile()

            Connections {
                target: kcm
                function onCurrentWallpaperChanged () { main.updateSourceFile() }
                function onSelectedScreenChanged () { main.onScreenChanged() }

                function onConfigurationChanged() { main.onWallpaperConfigurationChanged() }
            }

            Connections {
                enabled: main.currentItem?.hasOwnProperty("saveConfig") ?? false
                target: kcm
                function onSettingsSaved() { main.currentItem.saveConfig(); }
            }

            Connections {
                enabled: main.currentItem != null
                target: main.currentItem
                function onConfigurationChanged() { kcm.needsSave = true; }
            }

            Connections {
                enabled: true
                target: kcm.wallpaperConfigModel
                function onWallpaperPluginsChanged() { main.updateSourceFile() }
            }

            // Assign sourceFile only to a useful value so StackView won't load emptyConfig on startup.
            function updateSourceFile() {
                const index = wallpaperComboBox.indexOfValue(kcm.currentWallpaper)
                wallpaperComboBox.currentIndex = index

                // An empty source means the plugin has no config page and the previous one
                // must still go; index < 0 means the plugin isn't resolved yet and nothing
                // should load, so that StackView stays empty on startup.
                if (index >= 0 && kcm.configuration) {
                    main.sourceFile = kcm.wallpaperPluginSource
                }
            }


            function onWallpaperConfigurationChanged() {
                const wallpaperConfig = kcm.configuration
                if (!wallpaperConfig) {
                    return;
                }
                if (!main.currentItem) {
                    // The configuration became available before any page was loaded
                    main.updateSourceFile()
                    return
                }
                if ("wallpaperConfiguration" in main.currentItem) {
                    main.currentItem.wallpaperConfiguration = wallpaperConfig;
                }
                wallpaperConfig.keys().forEach(key => {
                    const cfgKey = "cfg_" + key;
                    if (cfgKey in main.currentItem) {

                        var changedSignal = main.currentItem[cfgKey + "Changed"]
                        if (changedSignal) {
                            changedSignal.disconnect(appearanceRoot.onConfigurationChanged);
                        }
                        main.currentItem[cfgKey] = wallpaperConfig[key];

                        changedSignal = main.currentItem[cfgKey + "Changed"]
                        if (changedSignal) {
                            changedSignal.connect(appearanceRoot.onConfigurationChanged)
                        }
                    }
                })
            }

            function onScreenChanged() {
                if (!main.currentItem) {
                    main.updateSourceFile();
                    return ;
                }
                if ("screen" in main.currentItem) {
                    main.currentItem.screen = kcm.selectedScreen;
                }
            }

            function loadSourceFile() {
                const wallpaperConfig = kcm.configuration;
                const wallpaperPluginSource = main.sourceFile
                // BUG 407619: wallpaperConfig can be null before calling `ContainmentItem::loadWallpaper()`
                if (wallpaperConfig && wallpaperPluginSource) {
                    var props = {
                        "configDialog": kcm,
                        "wallpaperConfiguration": wallpaperConfig
                    };

                    // Some third-party wallpaper plugins need the config keys to be set initially.
                    // We should not break them within one Plasma major version, but setting everything
                    // will lead to an error message for every unused property (and some, like KConfigXT
                    // default values, are used by almost no plugin configuration). We load the config
                    // page in a temp variable first, then use that to figure out which ones we need to
                    // set initially.
                    // TODO Plasma 7: consider whether we can drop this workaround
                    // Hidden because destroy() only takes effect at the end of the event loop,
                    // so this second copy of the config page would be painted meanwhile.
                    const temp = Qt.createComponent(Qt.resolvedUrl(wallpaperPluginSource))
                                   .createObject(appearanceRoot, Object.assign({"visible": false}, props))
                    wallpaperConfig.keys().forEach(key => {
                        const cfgKey = "cfg_" + key;
                        if (cfgKey in temp) {
                            props[cfgKey] = wallpaperConfig[key]
                        }
                    })
                    if ("screen" in temp) {
                        props["screen"] = kcm.selectedScreen
                    }
                    temp.destroy()

                    var newItem = replace(Qt.resolvedUrl(wallpaperPluginSource), props)

                    wallpaperConfig.keys().forEach(key => {
                        const cfgKey = "cfg_" + key;
                        if (cfgKey in newItem) {
                            let changedSignal = main.currentItem[cfgKey + "Changed"]
                            if (changedSignal) {
                                changedSignal.connect(appearanceRoot.onConfigurationChanged)
                            }
                        }
                    });

                    const configurationChangedSignal = newItem.configurationChanged
                    if (configurationChangedSignal) {
                        configurationChangedSignal.connect(appearanceRoot.onConfigurationChanged)
                    }
                } else {
                    replace(emptyConfig)
                }
            }
        }
    }

}
