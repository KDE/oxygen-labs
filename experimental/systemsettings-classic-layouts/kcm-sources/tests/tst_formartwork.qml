// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtTest
import "../templates" as Oxygen

Item {
    id: page
    width: 900
    height: 640
    Oxygen.FormArtwork {
        id: artwork
        anchors.fill: parent
        metrics: Oxygen.FormMetrics { pageWidth: page.width }
        freeHeight: 300
    }

    TestCase {
        name: "FormArtwork"
        when: windowShown
        function test_availableSpace() {
            compare(artwork.size, 256);
            // Without a settings host no icon should be loaded.
            verify(!artwork.visible);
            verify(!artwork.soften);
            artwork.freeHeight = 0;
            page.width = 1200;
            verify(!artwork.soften);
            compare(artwork.size, 256);
            artwork.useSideMargin = false;
            verify(artwork.soften);
            artwork.useSideMargin = true;
            page.width = 300;
            verify(artwork.soften);
            compare(artwork.size, 256);
            page.height = 180;
            compare(artwork.size, 180);
            artwork.freeHeight = 180;
            verify(!artwork.soften);
        }
    }
}
