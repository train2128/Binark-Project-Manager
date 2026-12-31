import QtQuick
import QtQuick.Controls.Basic

ScrollBar {
    id: s
    minimumSize: 0.08
    contentItem: Rectangle {
        implicitWidth: 6
        implicitHeight: 6
        radius: 3
        color: Theme.text3
        opacity: s.size < 1 && s.active ? (s.pressed ? 0.8 : 0.5) : 0
        Behavior on opacity { NumberAnimation { duration: 150 } }
    }
}
