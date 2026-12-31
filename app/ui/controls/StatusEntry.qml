import QtQuick

// Moves a project to another status, from a menu.
MenuBox.Entry {
    property var project: ({})
    property string to
    text: to === "archived" ? "Archive" : "Move to " + Theme.status(to).title
    glyph: to
    enabled: project.status !== to
    opacity: enabled ? 1 : 0.4
    onTriggered: Ui.setStatus(project.id, to)
}
