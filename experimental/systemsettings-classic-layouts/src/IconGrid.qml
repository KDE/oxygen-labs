// SPDX-License-Identifier: GPL-2.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.oxygen.systemsettings

QQC2.Control {
    id: root

    property QtObject navigation
    property var pages: null
    property list<string> titles
    property int cellWidth: 140
    property int gridWidth: width
    readonly property int iconSize: 48

    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false
    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true
    background: Rectangle { color: root.Kirigami.Theme.backgroundColor }

    function reveal(tile: Item): void {
        const top = tile.mapToItem(groups, 0, 0).y;
        if (top < view.contentY)
            view.contentY = top;
        else if (top + tile.height > view.contentY + view.height)
            view.contentY = top + tile.height - view.height;
    }

    function selectRow(row: int, focusTile: bool): void {
        Qt.callLater(() => {
            groups.forceLayout();
            for (let i = 0; i < sections.count; ++i) {
                const tile = sections.itemAt(i).tiles.itemAt(row)?.item;
                if (tile) {
                    if (focusTile)
                        tile.forceActiveFocus(Qt.TabFocusReason);
                    reveal(tile);
                    return;
                }
            }
        });
    }

    // Search shortcuts have different widths. Navigate by screen position
    // so the same keys work across wrapped rows and mirrored layouts.
    function moveFocus(from: Item, dx: int, dy: int): void {
        const origin = from.mapToItem(groups, from.width / 2, 0);
        let best = null;
        let distance = Infinity;
        for (let i = 0; i < sections.count; ++i) {
            const tiles = sections.itemAt(i).tiles;
            for (let j = 0; j < tiles.count; ++j) {
                const tile = tiles.itemAt(j)?.item;
                if (!tile?.enabled)
                    continue;
                const point = tile.mapToItem(groups, tile.width / 2, 0);
                const x = point.x - origin.x;
                const y = point.y - origin.y;
                if (dx ? (y !== 0 || dx * x <= 0) : dy * y <= 0)
                    continue;
                const score = Math.abs(y) * root.width + Math.abs(x);
                if (score < distance) {
                    best = tile;
                    distance = score;
                }
            }
        }
        best?.forceActiveFocus(Qt.TabFocusReason);
    }

    component IconTile: QQC2.ItemDelegate {
        id: tile
        required property int row
        required property bool lastSection
        required property var entry
        readonly property bool shortcut: tile.entry.shortcut
        readonly property real fade: tile.entry.fadeAmount
        readonly property bool branch: tile.entry.hasNextShortcut
        readonly property string toggle: tile.entry.switchName ?? ""
        enabled: tile.entry.matchRank > 0
        text: tile.entry.display
        Accessible.name: text
        Accessible.description: tile.entry.isCategory ? i18n("Opens a group of settings") : ""
        // Reserve the switch strip between sections, but avoid trailing scroll space.
        implicitHeight: caption.y + caption.implicitHeight + (lastSection && !toggle ? 0 : toggleLoader.height) + 2
        padding: 0
        highlighted: visualFocus
        transform: Translate { x: tile.entry.travel * (root.LayoutMirroring.enabled ? -1 : 1) }
        QQC2.ToolTip.text: tile.entry.toolTip ?? ""
        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        QQC2.ToolTip.visible: hovered && QQC2.ToolTip.text.length > 0
        onClicked: root.navigation.openIcon(row)
        onActiveFocusChanged: if (activeFocus) root.reveal(tile)
        Keys.onReturnPressed: clicked()
        Keys.onEnterPressed: clicked()
        Keys.onUpPressed: root.moveFocus(tile, 0, -1)
        Keys.onDownPressed: root.moveFocus(tile, 0, 1)
        Keys.onLeftPressed: root.moveFocus(tile, -1, 0)
        Keys.onRightPressed: root.moveFocus(tile, 1, 0)

        contentItem: Item {
            Rectangle {
                visible: !tile.entry.travel && (tile.shortcut || tile.branch)
                anchors.left: parent.left
                anchors.leftMargin: tile.shortcut ? 0 : (parent.width + root.iconSize) / 2 + 4
                anchors.right: parent.right
                anchors.rightMargin: tile.branch ? 0 : parent.width / 2
                y: 8
                height: 1
                color: tile.palette.text
                opacity: 0.15
            }
            Rectangle {
                visible: !tile.entry.travel && tile.shortcut
                anchors.horizontalCenter: parent.horizontalCenter
                y: 8
                height: glyph.y - y - 3
                width: 1
                color: tile.palette.text
                opacity: 0.15
            }
            Kirigami.Icon {
                id: glyph
                anchors.horizontalCenter: parent.horizontalCenter
                y: 4 + root.iconSize - height
                width: tile.shortcut ? 32 : root.iconSize
                height: width
                source: tile.entry.iconName
                active: tile.hovered
                opacity: 1 - tile.fade * (tile.shortcut ? 1 : 0.52)
            }
            Kirigami.Badge {
                anchors.left: glyph.right
                anchors.top: glyph.top
                width: Kirigami.Units.largeSpacing
                height: width
                visible: tile.entry.showDefaultIndicator && systemsettings.defaultsIndicatorsVisible
                type: Kirigami.Badge.Type.Warning
            }
            QQC2.Label {
                id: caption
                anchors.horizontalCenter: parent.horizontalCenter
                y: root.iconSize + 7
                // Reserve equal space on both sides so the text stays under the icon.
                width: parent.width - (disclosure.visible ? disclosure.width + Kirigami.Units.smallSpacing : 6)
                text: tile.text
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                font.weight: tile.branch ? Font.DemiBold : tile.font.weight
                font.pointSize: tile.shortcut && tile.font.pointSize > 9 ? tile.font.pointSize - 1 : tile.font.pointSize
                opacity: tile.shortcut ? Math.max(0, 1 - 3.5 * tile.fade) : 1 - 0.64 * tile.fade
            }
            Kirigami.Icon {
                id: disclosure
                visible: tile.entry.isCategory
                width: Kirigami.Units.iconSizes.small
                height: width
                anchors.verticalCenter: caption.verticalCenter
                anchors.left: caption.horizontalCenter
                anchors.leftMargin: Math.ceil(caption.contentWidth / 2) - Math.round(width / 8)
                source: tile.mirrored ? "pan-end-symbolic-rtl" : "pan-end-symbolic"
                color: caption.color
                opacity: caption.opacity * (tile.hovered || tile.visualFocus ? 1 : 0.7)
                Accessible.ignored: true
            }
            Loader {
                id: toggleLoader
                anchors.horizontalCenter: parent.horizontalCenter
                y: caption.y + caption.implicitHeight
                width: 36
                height: 20
                source: tile.toggle ? Qt.resolvedUrl(tile.toggle + ".qml") : ""
                onLoaded: item.tileHovered = Qt.binding(() => tile.hovered)
            }
        }
    }

    Flickable {
        id: view
        anchors.fill: parent
        clip: true
        contentWidth: width
        contentHeight: groups.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

        Column {
            id: groups
            width: view.width
            padding: 6
            spacing: 2 * padding
            Repeater {
                id: sections
                model: root.titles
                delegate: Column {
                    id: section
                    required property int index
                    required property string modelData
                    property alias tiles: entries
                    width: groups.width - 2 * groups.padding
                    visible: flow.implicitHeight > 0
                    spacing: groups.padding

                    OxygenCategoryTitle {
                        width: parent.width
                        text: section.modelData
                        Accessible.role: Accessible.Heading
                        Accessible.name: text
                    }

                    Flow {
                        id: flow
                        x: root.LayoutMirroring.enabled ? section.width - width - 7 : 7
                        width: root.gridWidth
                        Repeater {
                            id: entries
                            model: root.pages
                            delegate: Loader {
                                id: slot
                                required property int index
                                required property var model
                                active: model.sectionNumber === section.index
                                visible: active
                                width: model.slotRect.width || root.cellWidth
                                sourceComponent: IconTile {
                                    row: slot.index
                                    lastSection: section.index === sections.count - 1
                                    entry: slot.model
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        visible: root.pages !== null && groups.implicitHeight <= 2 * groups.padding
        text: i18n("No settings match your search.")
    }
}
