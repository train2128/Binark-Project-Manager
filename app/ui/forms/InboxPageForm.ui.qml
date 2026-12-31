import QtQuick
import QtQuick.Controls.Basic

Item {
    property bool empty: false
    property bool selecting: false
    property bool carrying: false
    property alias grid: grid
    property alias dock: dock
    property alias strip: strip
    property alias slots: slots
    Txt { id: head; x: 30; y: 16; text: "Inbox pinboard"; size: Theme.title; bold: true }
    Txt { x: 30; anchors.top: head.bottom; text: "Drag a capture onto a project below. Or select one and press 1–4 to mark it Task, Bug, Request or Note."; color: Theme.text2; width: capture.x - 50 }
    CaptureField { id: capture; width: 400; anchors { right: parent.right; rightMargin: 30; top: parent.top; topMargin: 16 } }
    Txt { visible: empty; anchors.centerIn: grid; text: "Inbox is empty."; color: Theme.text3; size: Theme.name }
    GridView {
        id: grid
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: dock.top; leftMargin: 30; rightMargin: 12; topMargin: 94; bottomMargin: 12 }
        cellWidth: width / Math.max(1, Math.floor(width / 300))
        cellHeight: 168
        clip: true
        acceptedButtons: Qt.NoButton
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: Scroll {}
    }
    Rectangle {
        id: dock
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 18 }
        height: 138
        radius: Theme.panelRadius
        color: Theme.column
        border.color: carrying ? Theme.accent : Theme.borderStrong
        Txt { x: 16; y: 9; text: selecting ? "CLICK A PROJECT TO FILE THE SELECTED CAPTURE" : "DROP ON A PROJECT"; mono: true; size: Theme.tiny; bold: true; color: Theme.text3 }
        Flickable {
            id: strip
            anchors { fill: parent; margins: 12; topMargin: 34 }
            contentWidth: row.width
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.horizontal: Scroll {}
            Row { id: row; spacing: 12; Repeater { id: slots } }
        }
    }
}
