import QtQuick
import QtQuick.Controls.Basic

ListView {
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: Scroll {}
}
