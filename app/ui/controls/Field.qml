import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: f
    property string glyph
    property bool mono: false
    property bool clears: false     // Escape empties it (in a dialog, Escape closes the dialog instead)
    signal stepped(int by)          // the up and down keys
    Keys.onDownPressed: stepped(1)
    Keys.onUpPressed: stepped(-1)
    Keys.onEscapePressed: e => { e.accepted = clears; if (clears) { clear(); focus = false } }
    implicitHeight: Theme.touch ? 44 : 36
    leftPadding: glyph ? 36 : 12
    color: Theme.text
    placeholderTextColor: Theme.text3
    selectionColor: Theme.accent
    selectedTextColor: Theme.accentText
    selectByMouse: true
    font.family: mono ? Theme.mono : Theme.font
    font.pixelSize: Theme.normal
    Accessible.name: placeholderText
    background: Rectangle {
        radius: Theme.radius
        color: Theme.field
        border.color: f.activeFocus ? Theme.accent : Theme.border
        border.width: f.activeFocus ? 2 : 1
        Behavior on border.color { ColorAnimation { duration: 120 } }
        Icon {
            visible: f.glyph !== ""
            name: f.glyph
            x: 12
            anchors.verticalCenter: parent.verticalCenter
            color: f.activeFocus ? Theme.accent : Theme.text3
        }
    }
}
