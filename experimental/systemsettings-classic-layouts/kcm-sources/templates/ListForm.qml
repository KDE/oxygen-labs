// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// A form in a header or footer may be inside a padded container. Centre
// the same content width in that container to avoid counting the inset twice.
Kirigami.FormLayout {
    Layout.alignment: Qt.AlignHCenter
    Layout.fillWidth: true
    Layout.minimumWidth: 0
    Layout.maximumWidth: settingsMetrics.contentWidth
    Layout.preferredWidth: settingsMetrics.contentWidth
}
