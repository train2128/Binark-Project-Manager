import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property var was: ({})
    property alias label: label
    property alias owner: owner
    property alias command: command
    spacing: 12
    RowLayout {
        spacing: 12
        Labeled { label: "Name"; Field { id: label; Layout.fillWidth: true; text: was.label ?? "" } }
        Labeled { label: "Project"; ProjectSelect { id: owner; Layout.fillWidth: true; value: was.project ?? "" } }
    }
    Labeled { label: "Command or session ID"; Field { id: command; mono: true; Layout.fillWidth: true; text: was.sessionId ?? "" } }
}
