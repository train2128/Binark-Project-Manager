import QtQuick

BoardPageForm {
    id: page
    archivedCount: Workspace.live.count("archivedProjects")
    empty: Workspace.live.count("projects") === 0
    segments.onPicked: key => view = key
    archive.onClicked: Ui.open("ArchivePanel")
    firstProject.onClicked: Ui.open("ProjectDialog")
    swap.views: ({ board: board, map: map })

    Component {
        id: board
        Item {
            Kanban {
                id: kb
                objectName: "projectBoard"
                anchors.fill: parent
                query: "projects"
                group: "status"
                headerIcons: true
                columns: Theme.statuses.filter(s => s.key !== "archived")
                card: Component { ProjectCard {} }
                dropTarget: page.archive
                onOverTargetChanged: page.archiveHot = overTarget
                onDroppedOnTarget: id => Ui.setStatus(id, "archived")
                onOpened: id => Ui.openProject(id)
                onAddTo: key => Ui.open("ProjectDialog", { status: key })
                onMoved: (id, from, to) => Ui.saidMoved(id, from, to)
            }
            LinkLines { anchors.fill: parent; board: kb }
        }
    }
    Component { id: map; LinksMap {} }
}
