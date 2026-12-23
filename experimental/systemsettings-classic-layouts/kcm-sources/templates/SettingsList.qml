// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kcmutils as KCM

// Keep the full list viewport, while forms above and below it share
// SettingsForm's label and field columns.
KCM.ScrollViewKCM {
    id: page
    readonly property FormArtwork artwork: FormArtwork {
        parent: page
        anchors.fill: parent
        anchors.topMargin: page.header?.height ?? 0
        anchors.bottomMargin: page.footer?.height ?? 0
        metrics: page.formMetrics
        freeHeight: page.view ? page.view.height - page.view.contentHeight : 0
        useSideMargin: false
    }
    readonly property FormMetrics formMetrics: FormMetrics { pageWidth: page.width }
}
