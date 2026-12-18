// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import QtTest
import "../templates" as Oxygen

Item {
    id: page
    width: 50 * metrics.unit
    height: 12 * metrics.unit
    Oxygen.FormMetrics {
        id: metrics
        pageWidth: page.width
    }
    Oxygen.ListSection {
        id: heading
        width: page.width
        text: "Devices"
    }
    Oxygen.ListEntry {
        id: entry
        y: heading.height
        width: page.width
        contentItem: Oxygen.OptionField {
            id: options
            metrics: entry.rowMetrics
            availableWidth: entry.availableWidth
            Item {
                id: title
                Layout.fillWidth: true
                implicitHeight: metrics.unit
            }
            Item {
                id: actions
                implicitWidth: metrics.mediumWidth
                implicitHeight: metrics.unit
            }
        }
    }

    TestCase {
        name: "ListForms"
        when: windowShown
        function test_resize() {
            for (const units of [50, 30, 18, 50]) {
                page.width = units * metrics.unit;
                tryCompare(entry, "availableWidth", metrics.contentWidth);
                tryCompare(entry, "leftPadding", metrics.inset);
                const caption = heading.children[0];
                tryCompare(caption, "x", metrics.inset);
                tryCompare(caption, "width", metrics.contentWidth);
                const singleRow = metrics.contentWidth >= metrics.largeWidth;
                tryCompare(options, "columns", singleRow ? 2 : 1);
                tryCompare(title, "width", singleRow
                    ? metrics.contentWidth - metrics.mediumWidth - metrics.fieldGap : metrics.contentWidth);
                tryCompare(actions, "x", singleRow ? title.width + metrics.fieldGap : 0);
                tryCompare(actions, "y", singleRow ? 0 : title.height + metrics.rowGap);
            }
        }
        function test_fieldWidth() {
            page.width = 50 * metrics.unit;
            options.availableWidth = metrics.fieldSpace;
            tryCompare(options, "columns", 2);
            options.availableWidth = metrics.fieldSpace - 1;
            tryCompare(options, "columns", 1);
            options.availableWidth = Qt.binding(() => entry.availableWidth);
        }
    }
}
