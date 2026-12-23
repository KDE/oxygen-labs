// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kcmutils as KCM

// Use the same page for a single group or any number of titled groups.
// The module retains its existing controls, bindings, actions and messages.
KCM.SimpleKCM {
    id: page
    readonly property FormArtwork artwork: FormArtwork {
        parent: page
        anchors.fill: parent
        anchors.topMargin: page.header?.height ?? 0
        anchors.bottomMargin: page.footer?.height ?? 0
        metrics: page.formMetrics
        freeHeight: page.flickable ? page.flickable.height - page.flickable.contentHeight - page.topPadding : 0
    }
    readonly property FormMetrics formMetrics: FormMetrics { pageWidth: page.width }

    leftPadding: formMetrics.inset
    rightPadding: formMetrics.inset
    bottomPadding: formMetrics.columnGap
}
