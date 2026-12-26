pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: backdrop

    required property Item panel
    required property Item desktop
    required property real sceneScale
    required property rect sampleArea
    readonly property int panelIndex: panel.parent.children.indexOf(panel)

    visible: false
    layer.enabled: true

    ShaderEffectSource {
        anchors.fill: parent
        sourceItem: backdrop.desktop
        sourceRect: {
            const area = backdrop.sampleArea
            const origin = backdrop.panel.parent.mapToItem(backdrop.desktop, area.x, area.y)
            const scale = backdrop.sceneScale
            return Qt.rect(origin.x, origin.y, area.width * scale, area.height * scale)
        }
    }

    Item {
        anchors.fill: parent
        Repeater {
            model: backdrop.panel.parent.children
            delegate: ShaderEffectSource {
                required property Item modelData
                required property int index

                // Equal z values follow sibling order. Never capture ourselves or a higher window.
                readonly property bool below: modelData.z < backdrop.panel.z
                    || (modelData.z === backdrop.panel.z && index < backdrop.panelIndex)
                readonly property bool overlaps: sourceRect.x < modelData.width && sourceRect.y < modelData.height
                    && sourceRect.x + sourceRect.width > 0 && sourceRect.y + sourceRect.height > 0

                anchors.fill: parent
                z: modelData.z
                sourceRect: Qt.rect(backdrop.sampleArea.x - modelData.x, backdrop.sampleArea.y - modelData.y,
                                    backdrop.sampleArea.width, backdrop.sampleArea.height)
                sourceItem: below && modelData.visible && overlaps ? modelData : null
            }
        }
    }
}
