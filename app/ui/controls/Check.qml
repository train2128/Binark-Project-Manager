import QtQuick
import QtQuick.Controls.Basic

CheckBox {
    id: c
    padding: 0
    spacing: 9
    implicitHeight: Theme.touch ? 36 : 24
    indicator: Rectangle {
        width: 18; height: 18; radius: 5
        anchors.verticalCenter: parent.verticalCenter
        color: c.checked ? Theme.accent : Theme.field
        border.color: c.checked || c.visualFocus ? Theme.accent : Theme.borderStrong
        Behavior on color { ColorAnimation { duration: 120 } }
        Icon {
            anchors.centerIn: parent
            scale: c.checked ? 1 : 0
            Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutBack } }
            name: "check"; color: Theme.accentText; size: 13
        }
    }
    contentItem: Txt { leftPadding: 27; text: c.text }
}
