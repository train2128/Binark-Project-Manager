import QtQuick

// A project in the dock, to drop a capture on. Without a project it makes a new one.
Rectangle {
    property var project: ({})
    property var status: ({})
    property bool hot: false        // a capture is held over it
    property string dropText
    property color ideaColor
    property alias mouse: mouse
    width: 222
    radius: Theme.cardRadius
    color: hot ? Theme.selected : mouse.containsMouse ? Theme.hover : Theme.card
    border.color: hot ? Theme.accent : Theme.border
    border.width: hot ? 2 : 1
    Column {
        visible: !!project.id
        x: 14; y: 10
        width: parent.width - 28
        spacing: 4
        Row {
            spacing: 8
            Dot { anchors.verticalCenter: parent.verticalCenter; color: status.color }
            Txt { width: 176; text: project.name ?? ""; bold: true }
        }
        Txt { text: (project.code ?? "") + " · " + status.title; mono: true; size: Theme.tiny; color: Theme.text3; width: parent.width }
        Counters { visible: !hot; project: parent.parent.project.id ?? "" }
        Pill { visible: hot; tint: Theme.orange; text: dropText }
    }
    Column {
        visible: !project.id
        anchors.centerIn: parent
        spacing: 6
        Icon { name: "idea"; size: 20; color: ideaColor; anchors.horizontalCenter: parent.horizontalCenter }
        Txt { text: "New idea project"; strong: true; color: Theme.text2 }
    }
    MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor }
}
