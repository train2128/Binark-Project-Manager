import QtQuick
import QtQuick.Layouts

// Paste what Claude printed, name it, save.
Rectangle {
    property bool pickProject: false
    property bool ready: false
    property bool found: false
    property string verdict
    property color verdictColor
    property bool typing: paste.activeFocus || name.activeFocus
    property alias paste: paste
    property alias owner: owner
    property alias name: name
    property alias save: save
    implicitHeight: paste.text ? 112 : 58
    clip: true
    radius: 12
    color: Theme.card
    border.color: typing ? Theme.accent : Theme.borderStrong
    border.width: typing ? 2 : 1
    Icon { x: 18; y: 19; name: "terminal"; size: 20; color: Theme.accent }
    Field {
        id: paste
        objectName: "sessionPaste"
        x: 40; y: 10
        width: parent.width - x - (tag.visible ? tag.width + 30 : 16)
        height: 38
        mono: text !== ""
        placeholderText: "Paste the command Claude gave you:  claude --resume …"
        background: null
    }
    Pill {
        id: tag
        visible: paste.text !== ""
        anchors { right: parent.right; rightMargin: 16; verticalCenter: paste.verticalCenter }
        glyph: found ? "check" : ""
        tint: verdictColor
        text: verdict
    }
    RowLayout {
        visible: paste.text !== ""
        anchors { left: parent.left; right: parent.right; leftMargin: 52; rightMargin: 16 }
        y: 60
        spacing: 12
        ProjectSelect { id: owner; objectName: "sessionOwner"; visible: pickProject; Layout.preferredWidth: 220 }
        Field { id: name; objectName: "sessionName"; Layout.fillWidth: true; placeholderText: "Name it, for example: Level 4 soft-lock" }
        Btn { id: save; objectName: "sessionSave"; text: "Save"; look: "primary"; implicitHeight: 36; implicitWidth: 92; enabled: ready }
    }
}
