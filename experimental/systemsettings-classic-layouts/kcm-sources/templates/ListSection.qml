// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami as Kirigami

Item {
    id: section
    property alias text: caption.text
    readonly property FormMetrics metrics: FormMetrics { pageWidth: section.width }
    implicitHeight: caption.implicitHeight + 2 * metrics.columnGap
    FormHeading {
        id: caption
        sectionMetrics: section.metrics
        anchors.centerIn: parent
        width: section.metrics.contentWidth
        level: 3
        type: Kirigami.Heading.Primary
        textFormat: Text.PlainText
    }
}
