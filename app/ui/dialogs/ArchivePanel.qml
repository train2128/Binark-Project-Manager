import QtQuick
import QtQuick.Controls.Basic

// Finished projects, from the right edge.
Drawer {
    id: d
    parent: Overlay.overlay
    edge: Qt.RightEdge
    interactive: false
    y: 58
    width: Math.min(430, parent.width - 40)
    height: parent.height - y
    focus: true
    closePolicy: Popup.CloseOnPressOutside
    // Not left to the focused item: that may be a Restore button that just went away.
    Shortcut { enabled: d.opened; sequence: "Escape"; onActivated: d.close() }
    topPadding: 20; bottomPadding: 20; leftPadding: 22; rightPadding: 22
    Overlay.modal: Rectangle { color: Theme.veilSoft; Behavior on opacity { NumberAnimation { duration: 180 } } }
    enter: Transition { NumberAnimation { property: "position"; to: 1; duration: Theme.slide; easing.type: Easing.OutCubic } }
    exit: Transition { NumberAnimation { property: "position"; to: 0; duration: 160; easing.type: Easing.InCubic } }
    background: Rectangle { color: Theme.card; Rectangle { width: 1; height: parent.height; color: Theme.borderStrong } }
    RecordModel { id: projects; query: "archivedProjects" }
    contentItem: ArchivePanelForm {
        empty: projects.count === 0
        close.onClicked: d.close()
        list.model: projects
        list.delegate: ArchiveRowForm {
            required property var rec
            width: ListView.view.width
            name: rec.name
            about: rec.code + (rec.archivedAt ? " · archived " + Ui.ago(rec.archivedAt) : "")
            tap.onTapped: { d.close(); Ui.openProject(rec.id) }
            restore.onClicked: Ui.setStatus(rec.id, rec.archivedFrom ?? "active")
            remove.onClicked: Ui.open("DeleteProjectDialog", { recordId: rec.id })
        }
    }
}
