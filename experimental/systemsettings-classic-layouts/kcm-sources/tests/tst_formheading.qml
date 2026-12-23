// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import QtTest
import "../templates" as Oxygen

Item {
    id: page
    width: 50 * formMetrics.unit
    height: 12 * formMetrics.unit
    Oxygen.FormMetrics { id: formMetrics; pageWidth: page.width; stackPreview: true }
    Oxygen.FormHeading { id: reference; level: 3; visible: false }
    Oxygen.FormHeading { id: fieldLabel; level: 5; visible: false }

    ColumnLayout {
        id: form
        property int scrollbarWidth: 0
        width: formMetrics.contentWidth - scrollbarWidth
        Oxygen.FormHeading {
            id: heading
            Layout.fillWidth: true
            sectionMetrics: formMetrics
            level: 3
            text: "Session Restore"
        }
    }

    Component {
        id: alternateLine
        Item { implicitHeight: 6 }
    }

    TestCase {
        name: "SectionHeading"
        when: windowShown
        function test_sectionFont() {
            compare(heading.font.weight, Font.Light);
            fuzzyCompare(heading.font.pointSize, reference.font.pointSize * 1.4, 0.01);
            compare(fieldLabel.font.weight, Font.Normal);
            verify(heading.topPadding > 0);
            compare(heading.topPadding, formMetrics.sectionTopPadding);
            compare(fieldLabel.topPadding, reference.topPadding);
            formMetrics.stackPreview = false;
            compare(heading.font.weight, Font.Light);
            fuzzyCompare(heading.font.pointSize, reference.font.pointSize * 1.4, 0.01);
            compare(heading.topPadding, reference.topPadding);
            compare(fieldLabel.font.weight, Font.Normal);
            formMetrics.stackPreview = true;
        }

        function test_oxygenSeparator() {
            const rule = findChild(heading, "sectionRule");
            page.width = 50 * formMetrics.unit;
            heading.text = "Session Restore";
            formMetrics.widgetStyle = "Oxygen";
            tryVerify(() => rule.item instanceof Oxygen.EtchedSeparator);
            compare(rule.height, 2);
            compare(rule.y + 1, Math.round(heading.lastBaseline));
            heading.text = "";
            tryVerify(() => !(rule.item instanceof Oxygen.EtchedSeparator));
            heading.text = "Session Restore";
            formMetrics.widgetStyle = "Breeze";
            tryCompare(rule, "sourceComponent", formMetrics.standardLine);
            formMetrics.widgetStyle = "";
        }

        function test_lineStyle() {
            const rule = findChild(heading, "sectionRule");
            page.width = 50 * formMetrics.unit;
            heading.text = "Session Restore";
            const original = formMetrics.sectionLine;
            formMetrics.sectionLine = alternateLine;
            tryCompare(rule, "height", 6);
            compare(rule.y + 3, Math.round(heading.lastBaseline));
            formMetrics.sectionLine = Qt.binding(() => formMetrics.defaultSectionLine);
            compare(formMetrics.sectionLine, original);
        }

        function test_sharedColumns() {
            const metrics = formMetrics;
            page.width = 50 * metrics.unit;
            compare(metrics.controlOffset, 9 * metrics.unit + metrics.columnGap);
            compare(metrics.labelWidth, metrics.controlOffset - metrics.columnGap);
            compare(heading.leftPadding, 0);
            page.width = 44 * metrics.unit;
            compare(metrics.inset + metrics.controlOffset, 10 * metrics.unit + metrics.columnGap);
            compare(metrics.fieldSpace, metrics.largeWidth);
            page.width = 30 * metrics.unit;
            compare(metrics.labelWidth, 9 * metrics.unit);
            page.width = 29 * metrics.unit;
            compare(metrics.controlOffset, 0);
            compare(metrics.labelWidth, 0);
            page.width = 50 * metrics.unit;
        }

        function test_alignment() {
            const rule = findChild(heading, "sectionRule");
            verify(rule);
            verify(!findChild(heading, "leadingRule"));
            tryCompare(heading, "width", formMetrics.contentWidth);
            compare(heading.width - heading.rightPadding, formMetrics.labelArea);
            compare(heading.horizontalAlignment, Text.AlignRight);
            compare(rule.x, formMetrics.controlOffset);
            compare(rule.width, formMetrics.fieldSpace);
            verify(rule.visible);
            compare(rule.y, Math.round(heading.baselineOffset) - Math.floor(rule.height / 2));
            form.scrollbarWidth = 14;
            tryCompare(heading, "width", formMetrics.contentWidth - form.scrollbarWidth);
            compare(heading.width - heading.rightPadding, formMetrics.labelArea);
            compare(rule.x, formMetrics.controlOffset);
            form.scrollbarWidth = 0;
            heading.text = "A longer section heading";
            tryVerify(() => rule.x > formMetrics.controlOffset);
            tryCompare(heading, "lineCount", 1);
            compare(rule.x + rule.width, formMetrics.controlOffset + formMetrics.fieldSpace);
            verify(rule.x >= heading.contentWidth + formMetrics.columnGap);
            heading.text = "A very long translated section heading ".repeat(5);
            tryVerify(() => heading.lineCount > 1);
            compare(rule.x, formMetrics.maximumHeadingWidth + formMetrics.columnGap);
            tryVerify(() => rule.y > heading.baselineOffset);
            tryVerify(() => rule.y < heading.height);
            compare(rule.width, formMetrics.unit);
            heading.text = "";
            tryCompare(heading, "topPadding", 0);
            tryCompare(rule, "visible", true);
            compare(rule.x, formMetrics.controlOffset);
            compare(rule.width, formMetrics.fieldSpace);
            page.width = 18 * formMetrics.unit;
            tryCompare(heading, "width", formMetrics.contentWidth);
            compare(rule.x, 0);
            compare(rule.width, formMetrics.fieldSpace);
            heading.text = "General";
            tryVerify(() => rule.x > heading.contentWidth);
            compare(heading.horizontalAlignment, Text.AlignLeft);
            tryCompare(rule, "y", Math.round(heading.baselineOffset) - Math.floor(rule.height / 2));
            compare(rule.x + rule.width, formMetrics.fieldSpace);
        }
    }
}
