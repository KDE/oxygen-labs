// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami.controls as Controls
import org.kde.kirigami.platform as Platform
import org.kde.kirigami.primitives as Primitives

// Both Kirigami form layouts share this heading. Qt reports the first
// baseline, so advance by the wrapped lines for a multi-line title.
Controls.Heading {
    id: heading
    property QtObject sectionMetrics: null
    // FormLayout also uses this component for ordinary field labels.
    Binding {
        when: !!heading.sectionMetrics
        heading.font.pointSize: heading.Platform.Theme.defaultFont.pointSize * (heading.sectionMetrics?.sectionFontScale ?? 1)
        heading.font.weight: heading.sectionMetrics?.sectionFontWeight ?? Font.Normal
    }
    Binding {
        when: heading.sectionMetrics?.stackPreview ?? false
        heading.topPadding: heading.untitled ? 0 : (heading.sectionMetrics?.sectionTopPadding ?? 0)
    }
    readonly property bool inColumn: !!sectionMetrics && !sectionMetrics.stacked
    readonly property bool untitled: !!sectionMetrics && text.length === 0
    readonly property real lastBaseline: baselineOffset + (lineCount > 1 ? contentHeight * (lineCount - 1) / lineCount : 0)
    // Measure without wrapping or padding, using the same rich text,
    // mnemonic markup and font rendering as the visible heading.
    Text {
        id: titleMetrics
        font: heading.font
        visible: false
        renderType: heading.renderType
        textFormat: heading.textFormat
        text: heading.inColumn ? heading.text : ""
    }
    readonly property int titleWidth: !inColumn ? 0 : Math.max(sectionMetrics.labelArea,
        Math.min(Math.ceil(titleMetrics.implicitWidth) + 1, sectionMetrics.maximumHeadingWidth,
                 width - sectionMetrics.columnGap - sectionMetrics.unit))
    horizontalAlignment: inColumn ? Text.AlignRight : Text.AlignLeft
    wrapMode: Text.Wrap

    Layout.minimumHeight: untitled ? sectionMetrics.unit : 0
    Layout.preferredWidth: sectionMetrics ? sectionMetrics.contentWidth : -1
    // A vertical scrollbar can reduce the actual width of the form.
    rightPadding: inColumn ? Math.max(0, width - titleWidth) : 0

    Component {
        id: plainSeparator
        Primitives.Separator {}
    }

    Loader {
        objectName: "sectionRule"
        active: !!heading.sectionMetrics
        sourceComponent: heading.untitled ? plainSeparator : heading.sectionMetrics?.sectionLine ?? null
        x: !active ? 0 : heading.inColumn ? heading.titleWidth + heading.sectionMetrics.columnGap
            : heading.untitled ? 0 : Math.ceil(heading.contentWidth) + heading.sectionMetrics.columnGap
        y: heading.untitled ? Math.floor((heading.height - height) / 2) : Math.round(heading.lastBaseline) - Math.floor(height / 2)
        width: !active ? 0 : Math.max(0, Math.min(heading.width,
            heading.sectionMetrics.controlOffset + heading.sectionMetrics.fieldSpace) - x)
        visible: active && width >= heading.sectionMetrics.unit && (heading.inColumn || heading.untitled || heading.lineCount === 1)
    }
}
