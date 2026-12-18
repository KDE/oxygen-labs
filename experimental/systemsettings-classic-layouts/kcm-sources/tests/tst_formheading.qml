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
        width: formMetrics.contentWidth
        Oxygen.FormHeading {
            id: heading
            Layout.fillWidth: true
            sectionMetrics: formMetrics
            level: 3
            text: "Session Restore"
        }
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
            compare(heading.font.pointSize, reference.font.pointSize);
            compare(heading.font.weight, reference.font.weight);
            compare(heading.topPadding, reference.topPadding);
            formMetrics.stackPreview = true;
        }

        function test_alignment() {
            const rule = findChild(heading, "sectionRule");
            const leading = findChild(heading, "leadingRule");
            verify(rule && leading);
            tryCompare(heading, "width", formMetrics.contentWidth);
            compare(heading.width - heading.rightPadding, formMetrics.labelArea);
            compare(heading.horizontalAlignment, Text.AlignRight);
            compare(rule.x, formMetrics.controlOffset);
            compare(rule.width, formMetrics.fieldSpace);
            verify(rule.visible);
            compare(rule.y, Math.round(heading.baselineOffset));
            verify(leading.visible);
            compare(leading.y, rule.y);
            compare(leading.x, 0);
            compare(formMetrics.labelArea - Math.round(heading.contentWidth) - leading.width,
                    rule.x - formMetrics.labelArea);
            heading.text = "A longer section heading that wraps within the label column";
            tryVerify(() => heading.lineCount > 1);
            compare(rule.x, formMetrics.controlOffset);
            tryVerify(() => rule.y > heading.baselineOffset);
            tryVerify(() => rule.y < heading.height);
            compare(leading.y, rule.y);
            verify(heading.lastLineWidth > 0);
            compare(leading.width + Math.round(heading.lastLineWidth) + formMetrics.columnGap, formMetrics.labelArea);
            heading.text = "";
            tryCompare(heading, "topPadding", 0);
            tryCompare(leading, "visible", false);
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
            verify(!leading.visible);
            tryCompare(rule, "y", Math.round(heading.baselineOffset));
            compare(rule.x + rule.width, formMetrics.fieldSpace);
        }
    }
}
