// SPDX-License-Identifier: LGPL-2.0-only

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.oxygen.systemsettings

QQC2.ItemDelegate {
    id: groupTitle
    width: ListView.view?.width ?? 0
    Accessible.name: text
    Accessible.description: i18n("Open common controls for %1", text)
    Accessible.onPressAction: clicked()
    implicitHeight: caption.implicitHeight
    // The common title painter owns the margins in both views.
    topPadding: 0
    bottomPadding: 0
    leftPadding: 0
    rightPadding: 0
    topInset: 0
    bottomInset: 0
    leftInset: 0
    rightInset: 0
    background: Rectangle { color: groupTitle.palette.base }
    contentItem: OxygenCategoryTitle {
        id: caption
        text: groupTitle.text
        iconName: groupTitle.icon.name
        selected: groupTitle.highlighted
        hovered: groupTitle.hovered
        pressed: groupTitle.down
    }
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()
}
