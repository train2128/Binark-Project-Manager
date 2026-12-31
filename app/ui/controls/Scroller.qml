import QtQuick
import QtQuick.Controls.Basic

// A scrolling area that is as tall as what is inside it.
Flickable {
    clip: true
    contentHeight: contentItem.childrenRect.height + 4
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: Scroll {}
}
