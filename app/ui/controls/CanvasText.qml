import QtQuick

// The box for typing text on the canvas. Escape or Ctrl+Enter finishes it; Enter starts a new line.
TextEdit {
    id: t
    signal done()
    visible: false
    width: Math.max(implicitWidth + 2, 40)
    padding: 0
    selectByMouse: true
    wrapMode: TextEdit.NoWrap
    textFormat: TextEdit.PlainText
    font.family: Theme.font
    selectionColor: Theme.selected
    selectedTextColor: color
    // Escape belongs to this box while it is open, not to the page's "back to the board".
    Keys.onShortcutOverride: e => e.accepted = e.key === Qt.Key_Escape
    Keys.onEscapePressed: done()
    Keys.onPressed: e => {
        if ((e.key === Qt.Key_Return || e.key === Qt.Key_Enter) && (e.modifiers & Qt.ControlModifier)) {
            e.accepted = true
            done()
        }
    }
    onActiveFocusChanged: if (!activeFocus) done()
    Rectangle {
        anchors { fill: parent; margins: -4 }
        z: -1
        radius: 4
        color: "transparent"
        border.color: Theme.accent
        border.width: 1
    }
}
