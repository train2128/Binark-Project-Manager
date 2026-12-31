import QtQuick

ProjectPageForm {
    id: page
    property string projectId
    // A switch in the project's details; projects that already have meetings show them anyway.
    readonly property bool meets: project.showMeetings ?? Workspace.live.count("meetings", { project: projectId }) > 0
    function editDetails() { Ui.open("ProjectDialog", { recordId: projectId }) }

    project: Workspace.live.get(projectId)
    status: Theme.status(project.status)
    session: Ui.lastSession(projectId)
    folder: Ui.osPath(project)
    repoName: Ui.repoName(project.repo ?? "")
    sessionText: session ? "Last session: " + session.label + " · " + Ui.ago(session.usedAt) : "No session saved for this project yet."
    tabs: [{ key: "tracker", title: "Tracker" }, { key: "notes", title: "Notes" }, { key: "canvas", title: "Canvas" }, { key: "sessions", title: "Sessions" }]
          .concat(meets ? [{ key: "meetings", title: "Meetings" }] : [])
    tab: tabs.some(t => t.key === Ui.projectTab) ? Ui.projectTab : "tracker"
    // Deleted here or on another device: back to the board.
    onProjectChanged: if (!project.id) Qt.callLater(() => { if (!page.project.id) Ui.go("board") })

    back.onClicked: Ui.go("board")
    statusTap.onTapped: statusMenu.popup(statusPill, 0, 28)
    edit.onClicked: editDetails()
    currentRow.tap.onTapped: editDetails()
    nextRow.tap.onTapped: editDetails()
    repoRow.tap.onTapped: project.repo ? Ui.check(Platform.openLink(project.repo)) : editDetails()
    folderRow.tap.onTapped: picker.pick(folder)
    openFolder.onClicked: folder ? Ui.check(Platform.openFolder(folder)) : picker.pick("")
    setUp.onClicked: Ui.addSession(projectId)
    tabBar.onPicked: key => Ui.projectTab = key
    swap.views: ({ tracker: tracker, notes: notes, canvas: canvas, sessions: sessions, meetings: meetings })

    Shortcut { sequence: "Escape"; onActivated: Ui.go("board") }
    FolderPicker { id: picker; onPicked: path => Workspace.update(page.projectId, { [Ui.osPathField]: path }) }
    MenuBox {
        id: statusMenu
        StatusEntry { project: page.project; to: "idea" }
        StatusEntry { project: page.project; to: "active" }
        StatusEntry { project: page.project; to: "waiting" }
        StatusEntry { project: page.project; to: "archived" }
    }
    Component {
        id: tracker
        Kanban {
            objectName: "tracker"
            query: "items"
            where: ({ project: page.projectId })
            group: "state"
            columns: Theme.states
            addText: "Add"
            card: Component { ItemCard {} }
            onOpened: id => Ui.open("ItemDialog", { recordId: id })
            onAddTo: key => Ui.open("ItemDialog", { project: page.projectId, itemState: key })
        }
    }
    Component { id: notes; NotesView { projectId: page.projectId } }
    Component { id: canvas; CanvasView { projectId: page.projectId } }
    Component { id: sessions; SessionList { projectId: page.projectId } }
    Component { id: meetings; MeetingsView { projectId: page.projectId } }
}
