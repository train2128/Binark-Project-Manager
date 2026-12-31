import QtQuick

Item {
    property alias find: find
    Txt { x: 30; y: 20; text: "Sessions"; size: Theme.title; bold: true }
    Field {
        id: find
        objectName: "sessionFind"
        anchors { right: parent.right; rightMargin: 30; top: parent.top; topMargin: 16 }
        width: 290
        height: 38
        glyph: "search"
        clears: true
        placeholderText: "Find a session…"
    }
    SessionList { anchors { fill: parent; margins: 30; topMargin: 70; bottomMargin: 18 } find: find.text }
}
