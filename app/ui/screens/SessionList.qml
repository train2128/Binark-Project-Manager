import QtQuick

// Saved sessions, newest first: one project's, or all of them grouped by project.
SessionListForm {
    id: v
    property string find: ""
    property string fresh: ""
    property var found: []
    property string was: ""
    // Rebuilds the rows only when something shown in them changed.
    function refresh() {
        const words = find.toLowerCase().split(/\s+/).filter(w => w), out = [], at = {}
        for (const s of Workspace.list("sessions", projectId ? { project: projectId } : {})) {
            const p = Workspace.get(s.project ?? "")
            const text = [s.label, s.sessionId, s.device, p.name].join(" ").toLowerCase()
            if (!words.every(w => text.includes(w)))
                continue
            const key = p.id ?? ""
            if (!(key in at)) {
                at[key] = out.length
                out.push({ id: key, name: p.name ?? "No project", status: p.status ?? "idea", rows: [] })
            }
            out[at[key]].rows.push(s)
        }
        const now = JSON.stringify(out)
        if (now !== was) {
            was = now
            found = out
        }
    }
    readonly property int revision: Workspace.revision
    onRevisionChanged: refresh()
    onFindChanged: refresh()
    onProjectIdChanged: refresh()
    Component.onCompleted: refresh()

    emptyText: found.length ? "" : find ? "No session matches." : "Saved commands show up here, one click to copy."
    add.onSaved: id => fresh = id
    groups.model: found
    groups.delegate: SessionGroupForm {
        id: group
        required property var modelData
        width: parent?.width ?? 0
        name: modelData.name
        tint: Theme.status(modelData.status).color
        count: modelData.rows.length
        titled: v.projectId === ""
        linked: modelData.id !== ""
        tap.onTapped: if (linked) Ui.openProject(modelData.id, "sessions")
        Repeater {
            model: group.modelData.rows
            SessionRow {
                required property var modelData
                required property int index
                width: parent?.width ?? 0
                nameWidth: Math.min(250, width * 0.22)
                session: modelData
                divided: index > 0
                fresh: modelData.id === v.fresh
            }
        }
    }
}
