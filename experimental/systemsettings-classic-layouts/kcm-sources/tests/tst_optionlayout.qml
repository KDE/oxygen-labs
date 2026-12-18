// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls as QQC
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
        actionColumns: 3
    }
    QQC.CheckBox {
        id: option
        text: "Parent"
        // A style can include extra hit area in the indicator.
        indicator: Item { width: 40; height: 24 }
        contentItem: Text {
            text: option.text
            leftPadding: option.mirrored ? 0 : 24
            rightPadding: option.mirrored ? 24 : 0
        }
    }

    RowLayout {
        id: row
        y: option.height
        width: sizes.maximum
        QQC.ComboBox { id: selector; model: ["One", "Two"] }
        QQC.Button { id: action; text: "…" }
        Oxygen.FieldSizing {
            id: sizes
            metrics: metrics
            control: row
        }
    }
    QQC.CheckBox {
        id: effect
        text: "Enable effect"
        width: single.maximum
    }
    Oxygen.FieldSizing {
        id: single
        metrics: metrics
        control: effect
        hasAction: true
        actionSpace: Math.ceil(action.implicitWidth) + metrics.fieldGap
    }

    TestCase {
        name: "OptionLayout"
        when: windowShown
        function test_optionIndent() {
            compare(metrics.optionIndent(null), 0);
            for (const rtl of [false, true, false]) {
                option.LayoutMirroring.enabled = rtl;
                tryCompare(option, "mirrored", rtl);
                compare(metrics.optionIndent(option), 24);
                compare(metrics.captionInset(option), 24 + (rtl ? option.rightPadding : option.leftPadding));
            }
        }
        function test_optionalAction() {
            for (const units of [50, 30, 18, 50]) {
                page.width = units * metrics.unit;
                for (const visible of [true, false, true]) {
                    action.visible = visible;
                    const expected = Math.min(metrics.threeColumns, metrics.fieldSpace - single.actionSpace);
                    tryCompare(selector, "width", expected);
                    tryCompare(effect, "width", expected);
                    if (visible)
                        tryCompare(action, "x", expected + metrics.fieldGap);
                }
            }
        }
    }
}
