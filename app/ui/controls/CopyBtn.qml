import QtQuick

// Copies a session's command and confirms it.
Btn {
    id: b
    property var session
    property string usual: "primary"
    property string label: "Copy"
    look: done.running ? "ok" : usual
    glyph: done.running ? "check" : "copy"
    text: done.running ? "Copied" : label
    onClicked: { Ui.copySession(session); done.restart() }
    Timer { id: done; interval: 1800 }
}
