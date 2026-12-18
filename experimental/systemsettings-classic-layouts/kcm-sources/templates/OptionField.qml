// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts

// The first cell is an option, the second is a field or a row of actions.
// Both cells keep their order and move to separate lines when space runs out.
GridLayout {
    required property QtObject metrics
    property real availableWidth: metrics.fieldSpace
    columns: children.length > 1 && availableWidth >= metrics.mediumWidth + metrics.fieldGap + children[1].implicitWidth ? 2 : 1
    columnSpacing: metrics.fieldGap
    rowSpacing: metrics.rowGap
    Layout.fillWidth: true
}
