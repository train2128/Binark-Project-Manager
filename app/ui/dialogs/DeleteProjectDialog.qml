import QtQuick
import QtQuick.Layouts

Sheet {
    id: s
    property string recordId
    readonly property var parts: [["items", "task"], ["notes", "note"], ["sessions", "session"], ["meetings", "meeting"]]
        .map(([query, noun]) => [Workspace.count(query, { project: recordId }), noun])
        .filter(([n]) => n > 0).map(([n, noun]) => n + " " + noun + (n > 1 ? "s" : ""))
    title: "Delete this project?"
    acceptText: "Delete project"
    acceptLook: "danger"
    onAccepted: { close(); Ui.deleteProject(recordId) }
    DeleteProjectForm {
        Layout.fillWidth: true
        name: Workspace.get(s.recordId).name ?? ""
        contents: s.parts.join("  ·  ")
    }
}
