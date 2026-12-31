import QtQuick

Rectangle {
    property string name
    property string about
    property alias tap: tap
    property alias restore: restore
    property alias remove: remove
    height: 72
    radius: 11
    color: over.hovered ? Theme.hover : Theme.field
    border.color: Theme.border
    Hover { id: over }
    TapHandler { id: tap }
    Column {
        x: 16
        width: restore.x - 26
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4
        Txt { width: parent.width; text: name; size: Theme.large; bold: true }
        Txt { width: parent.width; text: about; size: Theme.small; color: Theme.text3 }
    }
    Btn {
        id: restore
        anchors { right: remove.left; rightMargin: 6; verticalCenter: parent.verticalCenter }
        glyph: "undo"; text: "Restore"; textSize: Theme.small; implicitHeight: 32
    }
    IconBtn {
        id: remove
        anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter }
        glyph: "trash"; tip: "Delete project"; tint: Theme.text3
    }
}
