// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

// Use the same sizing policy in FormEntry and FormLayout. Only inspect the
// form's own row and its leading controls, never a control's style internals.
QtObject {
    id: sizing
    required property QtObject metrics
    required property Item control
    property bool hasAction: false
    property int actionSpace: 0

    // A delegate may outlive its page during eviction. Keep callable
    // bindings here so they never invoke JS in a destroyed page context.
    function preferredWidth(control: Item): real {
        if (control instanceof T.ComboBox)
            return metrics.mediumWidth;
        if (control instanceof T.SpinBox)
            return control.implicitWidth > metrics.smallWidth ? metrics.mediumWidth : metrics.smallWidth;
        if (control instanceof T.TextField)
            return Math.min(metrics.largeWidth, control.Layout.maximumWidth);
        if (control instanceof T.Slider)
            return metrics.largeWidth;
        return -1;
    }

    readonly property Item field: metrics ? control : null
    readonly property bool column: field instanceof ColumnLayout
    // A FocusScope can wrap the row for keyboard navigation. Non-layout
    // helpers such as SettingStateBinding can follow the row.
    readonly property Item layoutItem: field instanceof FocusScope && field.children[0] instanceof RowLayout
        ? field.children[0] : field
    readonly property bool row: layoutItem instanceof RowLayout || layoutItem instanceof GridLayout
    readonly property Item first: row || column ? layoutItem.children[0] ?? null : null
    readonly property Item second: row ? layoutItem.children[1] ?? null : null
    readonly property bool twoInputs: row && layoutItem.children.length === 2
        && ((first instanceof T.ComboBox && second instanceof T.ComboBox)
            || (first instanceof T.SpinBox && second instanceof T.SpinBox))
    readonly property bool sliderPair: first instanceof T.Slider && second instanceof T.SpinBox
    readonly property bool sliderReadout: first instanceof T.Slider && second instanceof T.Label
    readonly property int pairWidth: twoInputs
        ? Math.max(preferredWidth(first), preferredWidth(second)) : 0
    readonly property bool actionRow: second instanceof T.AbstractButton
        && (first instanceof T.ComboBox || first instanceof T.Slider || first instanceof T.TextField
            || (first instanceof T.CheckBox && first.Layout.fillWidth))
    readonly property bool sharedAction: (metrics?.actionColumns ?? 0) > 0 && (actionRow
        || (hasAction && (field instanceof T.ComboBox || caption || first instanceof T.Slider)))
    readonly property bool caption: field instanceof T.RadioButton || field instanceof T.CheckBox
    readonly property int available: field ? Math.max(0, metrics.fieldSpace - actionSpace) : 0
    readonly property bool wrap: caption && field.implicitWidth > available

    // A negative preference leaves the original layout hint intact.
    readonly property int preferred: {
        if (!field)
            return -1;
        if (sharedAction) {
            const width = metrics.span(metrics.actionColumns);
            return actionRow ? width + metrics.fieldGap + Math.ceil(second.implicitWidth) : width;
        }
        // Longer action names can request an extra column. Keep every
        // selector on the same grid and within the available field space.
        if (field instanceof T.ComboBox && field.Layout.preferredWidth > metrics.mediumWidth)
            return field.Layout.preferredWidth <= metrics.threeColumns ? metrics.threeColumns : metrics.largeWidth;
        if (twoInputs)
            return 2 * pairWidth + metrics.fieldGap;
        if (sliderReadout)
            return metrics.threeColumns;
        if (sliderPair)
            return metrics.mediumWidth + metrics.fieldGap + preferredWidth(second);
        if (actionRow) {
            const width = first instanceof T.TextField ? metrics.threeColumns : metrics.mediumWidth;
            return second.visible ? width + metrics.fieldGap + Math.ceil(second.implicitWidth) : width;
        }
        if (hasAction && (first instanceof T.Slider || (caption && field.Layout.preferredWidth > 0)))
            return metrics.mediumWidth;
        return preferredWidth(field);
    }
    readonly property real maximum: preferred > 0 ? Math.min(available, preferred)
        : field ? Math.min(available, field.Layout.maximumWidth) : Infinity

    // RowLayout gives a hidden action's slot back to the field. Reserve
    // that space exactly once, including when a narrow page shrinks the row.
    readonly property Binding hiddenActionMargin: Binding {
        target: sizing.sharedAction && sizing.actionRow && !sizing.second.visible ? sizing.first.Layout : null
        property: "rightMargin"
        value: target ? sizing.metrics.fieldGap + Math.ceil(sizing.second.implicitWidth) : 0
    }
    readonly property Binding rowSpacing: Binding {
        target: sizing.twoInputs || sizing.sliderPair || sizing.sliderReadout || sizing.actionRow ? sizing.layoutItem : null
        property: target instanceof GridLayout ? "columnSpacing" : "spacing"
        value: sizing.metrics?.fieldGap ?? 0
    }

    readonly property Item spin: sliderPair ? second : column && first instanceof RowLayout
        && first.children[0] instanceof T.SpinBox ? first.children[0] : null
    readonly property Binding readoutWidth: Binding {
        target: sizing.sliderReadout ? sizing.second.Layout : null
        property: "preferredWidth"
        value: sizing.metrics?.smallWidth ?? 0
    }
    readonly property Binding firstHint: Binding {
        target: sizing.twoInputs ? sizing.first.Layout : null
        property: "preferredWidth"
        value: sizing.pairWidth
    }
    readonly property Binding secondHint: Binding {
        target: sizing.twoInputs ? sizing.second.Layout : sizing.spin?.Layout ?? null
        property: "preferredWidth"
        value: sizing.spin ? sizing.preferredWidth(sizing.spin) : sizing.pairWidth
    }
    readonly property Binding expandField: Binding {
        target: sizing.twoInputs || sizing.sliderReadout
            || (sizing.actionRow && (sizing.first instanceof T.TextField || sizing.first instanceof T.ComboBox))
            || (sizing.column && sizing.first instanceof T.Slider && sizing.hasAction)
            ? sizing.first.Layout : null
        property: "fillWidth"
        value: true
    }
    readonly property Binding expandSecond: Binding {
        target: sizing.twoInputs ? sizing.second.Layout : null
        property: "fillWidth"
        value: true
    }
    readonly property Binding wrapCaption: Binding {
        target: sizing.wrap && sizing.field.contentItem instanceof Text ? sizing.field.contentItem : null
        property: "wrapMode"
        value: Text.Wrap
    }
}
