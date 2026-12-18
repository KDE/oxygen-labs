// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC
import QtTest
import "../templates" as Oxygen

Item {
    id: root
    width: 50 * formMetrics.unit
    height: 10 * formMetrics.unit
    Oxygen.FormMetrics { id: formMetrics; pageWidth: root.width }

    component Pair: RowLayout {
        id: row
        width: sizing.maximum
        Oxygen.FieldSizing {
            id: sizing
            metrics: formMetrics
            control: row
        }
    }

    Pair {
        id: smalls
        // Use compact hints even on styles with a larger spin box by default.
        QQC.SpinBox { implicitWidth: 3 * formMetrics.unit }
        QQC.SpinBox { implicitWidth: 4 * formMetrics.unit }
    }
    Pair {
        id: mediums
        y: smalls.height
        QQC.ComboBox { model: ["A", "B"] }
        QQC.ComboBox { model: ["Short", "A somewhat longer value"] }
    }

    Pair {
        id: location
        QQC.TextField { readOnly: true }
        QQC.Button { text: "…" }
        Loader { visible: false }
    }
    FocusScope {
        id: fontField
        width: fontSizing.maximum
        implicitHeight: fontRow.implicitHeight
        RowLayout {
            id: fontRow
            anchors.fill: parent
            QQC.TextField { readOnly: true }
            QQC.Button { text: "…" }
        }
        Loader { visible: false }
        Oxygen.FieldSizing {
            id: fontSizing
            metrics: formMetrics
            control: fontField
        }
    }
    Pair {
        id: selector
        QQC.ComboBox { model: ["Short", "A longer selection"] }
        QQC.Button { text: "?" }
    }

    QQC.ComboBox {
        id: actionSelector
        model: ["Short", "Focus, click through, and raise on release"]
        Layout.preferredWidth: formMetrics.span(3)
        width: actionSizing.maximum
    }
    Oxygen.FieldSizing {
        id: actionSizing
        metrics: formMetrics
        control: actionSelector
    }

    Pair {
        id: readout
        QQC.Slider { }
        QQC.Label { text: "6,500 K" }
    }
    QQC.TextField {
        id: coordinate
        Layout.maximumWidth: formMetrics.mediumWidth
        width: coordinateSizing.maximum
    }
    Oxygen.FieldSizing {
        id: coordinateSizing
        metrics: formMetrics
        control: coordinate
    }

    TestCase {
        name: "FieldWidths"
        when: windowShown
        function checkPair(row, expected, actualWidth) {
            tryCompare(row, "width", actualWidth);
            tryCompare(row, "spacing", formMetrics.fieldGap);
            tryCompare(row.children[0], "width", expected);
            compare(row.children[1].x, expected + formMetrics.fieldGap);
            compare(row.children[1].x + row.children[1].width, actualWidth);
        }
        function test_repeatedFields() {
            for (const units of [50, 30, 18, 50]) {
                root.width = units * formMetrics.unit;
                for (const row of [location, fontRow, selector]) {
                    const action = row.children[1];
                    const preferred = row === selector ? formMetrics.mediumWidth : formMetrics.span(3);
                    const width = Math.min(formMetrics.fieldSpace, preferred + formMetrics.fieldGap + action.implicitWidth);
                    checkPair(row, width - formMetrics.fieldGap - action.implicitWidth, width);
                }
                compare(location.children[0].width, fontRow.children[0].width);
                location.children[0].text = "Very long folder name ".repeat(20);
                selector.children[0].currentIndex = 1;
            }
        }
        function test_tabSelector() {
            for (const units of [50, 30, 29, 18, 50]) {
                root.width = units * formMetrics.unit;
                tryCompare(actionSelector, "width", Math.min(formMetrics.span(3), formMetrics.fieldSpace));
                compare(formMetrics.stacked, units < 30);
            }
            actionSelector.Layout.preferredWidth = -1;
            tryCompare(actionSelector, "width", formMetrics.mediumWidth);
        }
        function test_displayFields() {
            for (const units of [50, 30, 29, 18, 50]) {
                root.width = units * formMetrics.unit;
                const actual = Math.min(formMetrics.fieldSpace, formMetrics.span(3));
                checkPair(readout, actual - formMetrics.smallWidth - formMetrics.fieldGap, actual);
                tryCompare(coordinate, "width", formMetrics.mediumWidth);
                selector.children[1].visible = false;
                tryCompare(selector.children[0], "width", formMetrics.mediumWidth);
                selector.children[1].visible = true;
            }
        }
        function test_alignment() {
            checkPair(smalls, formMetrics.smallWidth, formMetrics.mediumWidth);
            smalls.children[0].implicitWidth = formMetrics.smallWidth + 1;
            checkPair(smalls, formMetrics.mediumWidth, formMetrics.largeWidth);
            checkPair(mediums, formMetrics.mediumWidth, formMetrics.largeWidth);
            compare(formMetrics.span(8), 2 * formMetrics.largeWidth + formMetrics.fieldGap);
            mediums.children[1].currentIndex = 1;
            root.width = 18 * formMetrics.unit;
            checkPair(mediums, (formMetrics.fieldSpace - formMetrics.fieldGap) / 2, formMetrics.fieldSpace);
            root.width = 50 * formMetrics.unit;
            checkPair(mediums, formMetrics.mediumWidth, formMetrics.largeWidth);
        }
    }
}
