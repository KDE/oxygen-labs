// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami as Kirigami

// Leave the action toolbar and its overflow handling to Kirigami.
Kirigami.InlineViewHeader {
    id: header
    readonly property FormMetrics metrics: FormMetrics { pageWidth: header.width }
    leftPadding: metrics.inset
    rightPadding: metrics.inset
}
