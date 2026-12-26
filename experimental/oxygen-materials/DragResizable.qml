import QtQuick

Item {
    id: root

    property Item target: parent
    readonly property bool resizing: rightHandle.pressed || topHandle.pressed
    property var resizeRight: function(w) { root.target.width = w }
    property var resizeTop: function(h, top) {
        root.target.height = h
        root.target.y = top
    }
    property real minWidth: 200
    property real minHeight: 150
    property real maxWidth: Infinity
    property real maxHeight: Infinity
    property bool dragEnabled: true
    property bool leftEdge: true
    property bool rightEdge: true
    property bool topEdge: true
    property bool bottomEdge: true

    function bringToFront() {
        var siblings = root.target.parent.children
        var maxZ = 0
        for (let i = 0; i < siblings.length; i++) {
            if (siblings[i].z > maxZ) maxZ = siblings[i].z
        }
        root.target.z = maxZ + 1
    }

    // Center drag
    MouseArea {
        anchors.fill: parent
        anchors.margins: 8
        enabled: root.dragEnabled
        drag.target: root.target
        onPressed: { root.bringToFront() }
        onReleased: {
            root.target.x = Math.round(root.target.x)
            root.target.y = Math.round(root.target.y)
        }
    }

    // Right edge
    MouseArea {
        id: rightHandle
        width: 8
        anchors.right: parent.right
        anchors.rightMargin: -4
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        cursorShape: Qt.SizeHorCursor
        enabled: root.rightEdge
        property point pressPos
        property real startW
        onPressed: { pressPos = mapToItem(null, mouseX, mouseY); startW = root.target.width }
        onPositionChanged: {
            var pos = mapToItem(null, mouseX, mouseY)
            root.resizeRight(Math.round(Math.min(root.maxWidth, Math.max(root.minWidth, startW + pos.x - pressPos.x))))
        }
    }

    // Left edge
    MouseArea {
        width: 8
        anchors.left: parent.left
        anchors.leftMargin: -4
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        cursorShape: Qt.SizeHorCursor
        enabled: root.leftEdge
        property point pressPos
        property real startW
        property real startX
        onPressed: { pressPos = mapToItem(null, mouseX, mouseY); startW = root.target.width; startX = root.target.x }
        onPositionChanged: {
            var pos = mapToItem(null, mouseX, mouseY)
            var delta = Math.round(pos.x - pressPos.x)
            var newW = startW - delta
            if (newW >= root.minWidth && newW <= root.maxWidth) {
                root.target.width = Math.round(newW)
                root.target.x = Math.round(startX + delta)
            }
        }
    }

    // Bottom edge
    MouseArea {
        height: 8
        anchors.bottom: parent.bottom
        anchors.bottomMargin: -4
        anchors.left: parent.left
        anchors.right: parent.right
        cursorShape: Qt.SizeVerCursor
        enabled: root.bottomEdge
        property point pressPos
        property real startH
        onPressed: { pressPos = mapToItem(null, mouseX, mouseY); startH = root.target.height }
        onPositionChanged: {
            var pos = mapToItem(null, mouseX, mouseY)
            root.target.height = Math.round(Math.min(root.maxHeight, Math.max(root.minHeight, startH + pos.y - pressPos.y)))
        }
    }

    // Top edge
    MouseArea {
        id: topHandle
        height: 8
        anchors.top: parent.top
        anchors.topMargin: -4
        anchors.left: parent.left
        anchors.right: parent.right
        cursorShape: Qt.SizeVerCursor
        enabled: root.topEdge
        property point pressPos
        property real startH
        property real startY
        onPressed: { pressPos = mapToItem(null, mouseX, mouseY); startH = root.target.height; startY = root.target.y }
        onPositionChanged: {
            var pos = mapToItem(null, mouseX, mouseY)
            var delta = Math.round(pos.y - pressPos.y)
            var newH = startH - delta
            const h = Math.round(Math.min(root.maxHeight, Math.max(root.minHeight, newH)))
            root.resizeTop(h, startY + startH - h)
        }
    }

    // Bottom-right corner
    MouseArea {
        width: 8; height: 8
        anchors.right: parent.right
        anchors.rightMargin: -4
        anchors.bottom: parent.bottom
        anchors.bottomMargin: -4
        cursorShape: Qt.SizeFDiagCursor
        enabled: root.rightEdge && root.bottomEdge
        property point pressPos
        property real startW; property real startH
        onPressed: { pressPos = mapToItem(null, mouseX, mouseY); startW = root.target.width; startH = root.target.height }
        onPositionChanged: {
            var pos = mapToItem(null, mouseX, mouseY)
            root.target.width = Math.round(Math.min(root.maxWidth, Math.max(root.minWidth, startW + pos.x - pressPos.x)))
            root.target.height = Math.round(Math.min(root.maxHeight, Math.max(root.minHeight, startH + pos.y - pressPos.y)))
        }
    }
}
