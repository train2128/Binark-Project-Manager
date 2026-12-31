import QtQuick

NotesViewForm {
    id: v
    property string projectId
    property string current: ""
    open: current !== ""

    function first() { return notes.at(0).id ?? "" }
    function save() {
        timer.stop()
        if (current && title.text.trim() + body.text !== "")
            Workspace.update(current, { title: title.text, body: body.text })
    }
    function show(id) {
        if (id === current)
            return
        save()
        current = id
        fill(Workspace.get(id))
    }
    function fill(note) {
        if (note.title !== title.text)
            title.text = note.title ?? ""
        if (note.body !== body.text)
            body.text = note.body ?? ""
        timer.stop()
    }
    Component.onCompleted: {
        const wanted = Workspace.get(Ui.focusId)
        show(wanted.kind === "note" ? wanted.id : first())
        preview = body.text !== ""
    }
    Component.onDestruction: save()

    add.onClicked: {
        show(Workspace.add("note", { project: projectId, title: "Untitled note", body: "" }))
        preview = false
        title.forceActiveFocus()
        title.selectAll()
    }
    title.onTextEdited: timer.restart()
    title.onAccepted: { preview = false; body.area.forceActiveFocus() }
    body.area.onTextChanged: if (body.area.activeFocus) timer.restart()
    mode.onPicked: key => { save(); preview = key === "read" }
    reader.onLinkActivated: link => Ui.check(Platform.openLink(link))
    remove.onClicked: {
        const id = current
        timer.stop()
        current = ""
        Ui.removeWithUndo(id, "Note")
        show(first())
    }

    RecordModel { id: notes; query: "notes"; where: ({ project: v.projectId }) }
    list.model: notes
    list.delegate: NoteRowForm {
        required property var rec
        width: ListView.view.width
        title: rec.title || "Untitled note"
        when: Ui.ago(rec.updatedAt)
        current: v.current === rec.id
        mouse.onClicked: v.show(rec.id)
    }
    Timer { id: timer; interval: 700; onTriggered: v.save() }
    Connections {
        target: Workspace
        // Pick up edits from another device, unless something is being typed here.
        function onRevisionChanged() {
            if (!v.current || timer.running)
                return
            const note = Workspace.get(v.current)
            if (note.id)
                return v.fill(note)
            v.current = ""
            v.show(v.first())
        }
    }
}
