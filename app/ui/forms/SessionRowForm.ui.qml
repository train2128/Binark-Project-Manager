import QtQuick
import QtQuick.Layouts

// A saved session: its name, its command, and a button to copy it.
Rectangle {
    property var session: ({})
    property string command
    property string where
    property bool elsewhere: false  // saved on another computer
    property bool divided: false
    property int nameWidth: 250
    property real glow: 0
    property alias more: more
    height: 62
    radius: 11
    color: "transparent"
    Rectangle { anchors.fill: parent; radius: 11; color: Theme.accent; opacity: Math.max(glow, over.hovered ? 0.06 : 0) }
    Line { visible: divided; x: 16; width: parent.width - 32 }
    HoverHandler { id: over }
    RowLayout {
        anchors { fill: parent; leftMargin: 18; rightMargin: 10 }
        spacing: 12
        Column {
            Layout.preferredWidth: nameWidth
            Layout.maximumWidth: nameWidth
            spacing: 3
            Txt { width: parent.width; text: session.label ?? ""; size: Theme.large; bold: true }
            Row {
                spacing: 6
                Icon { name: "laptop"; size: 13; color: elsewhere ? Theme.orange : Theme.text3; anchors.verticalCenter: parent.verticalCenter }
                Txt { text: where; width: Math.min(implicitWidth, nameWidth - 20); size: Theme.small; color: Theme.text3 }
                HoverHandler { id: overDevice }
                Tip { visible: overDevice.hovered && elsewhere; text: "Claude keeps a session on the computer it was made on, so run this one on " + session.device + "." }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.minimumWidth: 60
            implicitHeight: 38
            radius: Theme.radius
            color: Theme.codeBg
            Txt { anchors { fill: parent; leftMargin: 14; rightMargin: 14 } text: command; mono: true; color: Theme.codeText; size: Theme.small }
        }
        CopyBtn { session: parent.parent.session; implicitWidth: 98; implicitHeight: 36 }
        IconBtn { id: more; glyph: "more"; tip: "More" }
    }
}
