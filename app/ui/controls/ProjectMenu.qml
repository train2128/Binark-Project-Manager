import QtQuick
import QtQuick.Controls.Basic

MenuBox {
    id: m
    property var project
    MenuBox.Entry { text: "Open"; glyph: "right"; onTriggered: Ui.openProject(m.project.id) }
    MenuBox.Entry { text: "Edit details"; glyph: "edit"; onTriggered: Ui.open("ProjectDialog", { recordId: m.project.id }) }
    MenuBox.Entry { text: "Open folder"; glyph: "folder"; onTriggered: Ui.check(Platform.openFolder(Ui.osPath(m.project))) }
    MenuBox.Entry { text: "Link to a project"; glyph: "link"; onTriggered: Ui.open("LinkDialog", { from: m.project.id }) }
    MenuBox.Entry { text: "Copy prompt for AI"; glyph: "copy"; enabled: Mirror.state === "on"; opacity: enabled ? 1 : 0.4; onTriggered: Ui.copyPrompt(m.project.id) }
    MenuSeparator { contentItem: Line {} }
    StatusEntry { project: m.project; to: "idea" }
    StatusEntry { project: m.project; to: "active" }
    StatusEntry { project: m.project; to: "waiting" }
    StatusEntry { project: m.project; to: "archived" }
    MenuSeparator { contentItem: Line {} }
    MenuBox.Entry { text: "Delete project…"; glyph: "trash"; tint: Theme.danger; onTriggered: Ui.open("DeleteProjectDialog", { recordId: m.project.id }) }
}
