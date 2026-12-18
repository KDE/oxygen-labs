// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kcmutils as KCM

// Keep the full list viewport, while forms above and below it share
// SettingsForm's label and field columns.
KCM.ScrollViewKCM {
    id: page
    readonly property FormMetrics formMetrics: FormMetrics { pageWidth: page.width }
}
