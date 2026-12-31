import QtQuick
import QtQuick.Controls.Basic

Switch {
    id: c
    padding: 0
    implicitHeight: Theme.touch ? 36 : 24
    indicator: Rectangle {
        width: 36; height: 20; radius: 10
        anchors.verticalCenter: parent.verticalCenter
        color: c.checked ? Theme.accent : Theme.borderStrong
        border.color: Theme.orange
        border.width: c.visualFocus ? 2 : 0
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        Rectangle {
            width: 14; height: 14; radius: 7; y: 3
            x: c.checked ? 19 : 3
            Behavior on x { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutCubic } }
        }
    }
    contentItem: Txt { leftPadding: 46; text: c.text }
}
