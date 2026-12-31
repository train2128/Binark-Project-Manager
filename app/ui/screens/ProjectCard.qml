import QtQuick

ProjectCardForm {
    id: c
    readonly property string pid: rec?.id ?? ""
    tint: Theme.status(rec?.status).color
    session: Ui.lastSession(pid)
    total: Workspace.live.count("items", { project: pid })
    done: Workspace.live.count("doneItems", { project: pid })
    versions: [rec?.currentVersion, rec?.nextVersion].filter(v => v).join("  →  ")
    created: "Created " + Ui.ago(rec?.createdAt)
    hot: over.hovered
    more.onClicked: menu.createObject(c).popup()
    HoverHandler { id: over }
    Component { id: menu; ProjectMenu { project: c.rec; onClosed: destroy(300) } }
}
