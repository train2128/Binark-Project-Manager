import QtQuick

Rectangle {
    property string title
    property string when
    property bool current: false
    property alias mouse: mouse
    height: 50
    radius: 9
    color: current ? Theme.selected : mouse.containsMouse ? Theme.hover : Theme.card
    border.color: Theme.border
    Txt { x: 12; y: 7; width: parent.width - 24; text: title; strong: true }
    Txt { x: 12; y: 27; width: parent.width - 24; text: when; size: Theme.tiny; color: Theme.text3 }
    MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true }
}
