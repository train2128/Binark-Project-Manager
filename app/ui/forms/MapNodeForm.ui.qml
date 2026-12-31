import QtQuick

Card {
    property string name
    property string about
    property color tint
    property bool chosen: false     // being moved, or about to be linked
    property alias hand: hand
    property alias plug: plug
    width: 210
    height: 64
    border.color: chosen ? Theme.accent : hot ? tint : Theme.border
    border.width: chosen ? 2 : 1
    lifted: hand.dragging
    hotColor: tint
    z: hand.dragging ? 1 : 0
    scale: hand.dragging ? 1.05 : 1
    Dot { x: 12; y: 14; size: 9; color: tint }
    Txt { x: 28; y: 8; width: parent.width - 48; text: name; bold: true }
    Txt { x: 28; y: 32; width: parent.width - 44; text: about; mono: true; size: Theme.tiny; color: Theme.text3 }
    DragArea {
        id: hand
        anchors.fill: parent
        touchScrolls: false
        cursorShape: dragging ? Qt.ClosedHandCursor : Qt.PointingHandCursor
    }
    Dot {
        size: 14
        x: parent.width - 7
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.accent
        border.color: Theme.card
        border.width: 2
        MouseArea {
            id: plug
            anchors { fill: parent; margins: -6 }
            cursorShape: Qt.CrossCursor
            preventStealing: true
        }
    }
}
