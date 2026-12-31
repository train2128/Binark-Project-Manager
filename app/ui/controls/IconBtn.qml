import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls.Basic as C

T.Button {
    id: b
    property string glyph
    property string tip
    property bool on: false         // the chosen one of a set, such as a drawing tool
    property color tint: on ? Theme.accent : Theme.text2
    property int size: Theme.touch ? 20 : 16
    property color hoverColor: Theme.hover
    implicitWidth: Theme.touch ? 40 : 28
    implicitHeight: Theme.touch ? 40 : 28
    hoverEnabled: true
    opacity: enabled ? 1 : 0.4
    Accessible.name: tip
    scale: down ? 0.9 : 1
    Behavior on scale { NumberAnimation { duration: 90; easing.type: Easing.OutCubic } }
    background: Rectangle {
        radius: 7
        color: b.on ? Theme.selected : b.hovered || b.visualFocus ? b.hoverColor : Qt.alpha(b.hoverColor, 0)
        Behavior on color { ColorAnimation { duration: Theme.quick } }
    }
    contentItem: Item {
        Icon { anchors.centerIn: parent; name: b.glyph; color: b.tint; size: b.size }
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
    Tip { text: b.tip; visible: b.hovered && b.tip !== "" }
}
