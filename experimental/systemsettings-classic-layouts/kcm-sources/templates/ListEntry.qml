// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls as QQC

// Preserve the full selection and drag area. Only inset the row contents.
QQC.ItemDelegate {
    id: row
    readonly property FormMetrics rowMetrics: FormMetrics { pageWidth: row.width }
    horizontalPadding: rowMetrics.inset
}
