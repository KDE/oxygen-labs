// SPDX-License-Identifier: LGPL-2.0-only

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.oxygen.systemsettings

QQC2.ItemDelegate {
    id: groupTitle
    width: ListView.view?.width ?? 0
    Accessible.name: text
    Accessible.description: i18n("Open common controls for %1", text)
    Accessible.onPressAction: clicked()
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false
    font.bold: true
    implicitHeight: caption.implicitHeight

    // Keep pinned headings opaque while rows scroll underneath them.
    Rectangle {
        anchors.fill: parent
        z: -2
        color: groupTitle.Kirigami.Theme.backgroundColor
    }

    // Leave selection, hover and press feedback to the same ItemDelegate
    // style as the child rows. Only idle headings have the recessed edge.
    OxygenCategoryTitle {
        id: caption
        anchors.fill: parent
        z: -0.5
        visible: !groupTitle.highlighted && !groupTitle.hovered && !groupTitle.down && !groupTitle.visualFocus
    }
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()
}
