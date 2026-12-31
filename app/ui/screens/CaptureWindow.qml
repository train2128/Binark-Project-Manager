import QtQuick

// The small window for a quick capture from anywhere.
Window {
    id: w
    signal done()
    width: 620
    height: 96
    flags: Qt.Dialog | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    title: "Binark quick capture"
    color: Theme.card
    x: Screen.virtualX + (Screen.width - width) / 2
    y: Screen.virtualY + Screen.height * 0.28
    function present() {
        capture.field.clear()
        show()
        raise()
        requestActivate()
        capture.field.forceActiveFocus()
    }
    function finish() {
        hide()
        done()
    }
    Rectangle { anchors.fill: parent; color: "transparent"; border.color: Theme.accent; border.width: 2 }
    CaptureField {
        id: capture
        anchors { left: parent.left; right: parent.right; margins: 16; verticalCenter: parent.verticalCenter }
        help: "Enter saves · Esc closes"
        onCaptured: w.finish()
    }
    Shortcut { sequence: "Escape"; onActivated: w.finish() }
}
