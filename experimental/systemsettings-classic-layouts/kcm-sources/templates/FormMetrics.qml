// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls as QQC
import org.kde.kirigami.platform as Platform

// All positions come from the page width. Long labels wrap inside the same column.
QtObject {
    property int pageWidth: 0
    readonly property int unit: Platform.Units.gridUnit
    readonly property int inset: Math.max(unit, Math.floor((pageWidth - 40 * unit) / 2))
    readonly property int contentWidth: Math.max(0, pageWidth - 2 * inset)
    readonly property bool stacked: contentWidth < 28 * unit
    readonly property int columnGap: Platform.Units.largeSpacing
    // A ten-unit column holds 56 of 59 sampled labels on one line.
    readonly property int minimumLabelWidth: 10 * unit
    readonly property int controlOffset: stacked ? 0 : Math.max(minimumLabelWidth + columnGap, Math.round(contentWidth / 3))
    readonly property int labelArea: Math.max(0, controlOffset - columnGap)
    readonly property int labelWidth: labelArea

    // Adjacent spans share one gap. Two small fields fit one medium field,
    // two medium fields fit one large field, and so on.
    readonly property int fieldGap: Platform.Units.smallSpacing
    readonly property int smallWidth: 6 * unit
    function span(columns: int): int {
        return columns * (smallWidth + fieldGap) - fieldGap;
    }
    readonly property int mediumWidth: span(2)
    readonly property int threeColumns: span(3)
    readonly property int largeWidth: span(4)
    readonly property int fieldSpace: Math.max(0, Math.min(largeWidth, contentWidth - controlOffset))

    // A group of repeated fields can share a column for optional actions.
    // Zero lets each field choose its usual width.
    property int actionColumns: 0

    // The style may give the indicator a larger hit area than its painted
    // width. Use the actual caption padding for one level of nesting.
    function optionIndent(option: Item): real {
        if (!option || !option.indicator)
            return 0;
        const label = option.contentItem;
        const inset = option.mirrored ? label?.rightPadding : label?.leftPadding;
        return inset > 0 ? inset : option.indicator.width + option.spacing;
    }

    function captionInset(option: Item): real {
        return optionIndent(option) + (option.mirrored ? option.rightPadding : option.leftPadding);
    }

    readonly property int rowGap: Platform.Units.mediumSpacing
    // Icon View and KCM Stack use extra spacing above section titles.
    // The active layout can change while a settings page stays open.
    readonly property bool iconPreview: typeof oxygenIconView !== "undefined" && !!oxygenIconView?.checked
    property bool stackPreview: Qt.application.name === "oxygen-kcm-stack" || iconPreview
    readonly property real sectionFontScale: 1.15 * 1.4
    readonly property int sectionFontWeight: Font.Light
    readonly property int sectionTopPadding: stackPreview ? Platform.Units.largeSpacing + Platform.Units.smallSpacing : 0
    property Component sectionLine: QQC.MenuSeparator {}
    readonly property int sectionGap: Platform.Units.largeSpacing * 2
}
