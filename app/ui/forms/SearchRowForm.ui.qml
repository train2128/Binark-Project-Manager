import QtQuick

Rectangle {
    property string glyph
    property string title
    property string place
    property bool current: false
    property alias mouse: mouse
    width: parent.width
    height: 44
    radius: 7
    color: current ? Theme.selected : "transparent"
    Icon { x: 12; anchors.verticalCenter: parent.verticalCenter; name: glyph; color: Theme.accent }
    Column {
        x: 40
        width: parent.width - 52
        anchors.verticalCenter: parent.verticalCenter
        Txt { width: parent.width; text: title; strong: true }
        Txt { width: parent.width; text: place; size: Theme.tiny; color: Theme.text3 }
    }
    MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true }
}
