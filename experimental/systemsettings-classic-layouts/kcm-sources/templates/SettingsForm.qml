// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kcmutils as KCM

// Use the same page for a single group or any number of titled groups.
// The module retains its existing controls, bindings, actions and messages.
KCM.SimpleKCM {
    id: page
    readonly property FormMetrics formMetrics: FormMetrics { pageWidth: page.width }

    leftPadding: formMetrics.inset
    rightPadding: formMetrics.inset
    topPadding: formMetrics.columnGap
    bottomPadding: formMetrics.columnGap
}
