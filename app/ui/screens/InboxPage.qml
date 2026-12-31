import QtQuick

InboxPageForm {
    id: page
    property string selected: ""
    property string dragId: ""
    property var dragRec: null
    property string over: ""    // project id, or "new"
    focus: true
    empty: captures.count === 0
    selecting: selected !== ""
    carrying: dragId !== ""
    Component.onCompleted: forceActiveFocus()
    RecordModel { id: captures; query: "captures" }
    RecordModel { id: projects; query: "openProjects" }

    function file(id, target) {
        const c = Workspace.get(id)
        if (!c.id)
            return
        let made, said
        if (target === "new") {
            made = Workspace.add("project", { name: c.text.split("\n")[0].slice(0, 60), summary: "", status: "idea" })
            Workspace.remove(id)
            said = "New idea: " + Workspace.get(made).name
        } else {
            made = Workspace.fileCapture(id, target, c.type)
            said = "Filed in " + Workspace.get(target).name + " · " + Theme.type(Workspace.get(made).type ?? "note").title
        }
        Ui.say(said, () => { Workspace.remove(made); Workspace.restore(id) })
        if (selected === id)
            selected = ""
    }
    Keys.onPressed: e => {
        const type = ({ [Qt.Key_1]: "task", [Qt.Key_2]: "bug", [Qt.Key_3]: "request", [Qt.Key_4]: "note" })[e.key]
        if (!selected)
            return
        e.accepted = true
        if (type) {
            Workspace.update(selected, { type: type })
        } else if (e.key === Qt.Key_Escape) {
            selected = ""
        } else if (e.key === Qt.Key_Delete) {
            const id = selected
            selected = ""
            Ui.removeWithUndo(id, "Capture")
        } else {
            e.accepted = false
        }
    }
    // Which project in the dock is at this point.
    function slotAt(p) {
        if (dock.mapFromItem(page, p.x, p.y).y < 0)
            return ""
        for (let i = 0; i < slots.count; i++) {
            const s = slots.itemAt(i), x = s.mapFromItem(page, p.x, p.y).x
            if (x >= 0 && x < s.width)
                return s.target
        }
        return ""
    }

    grid.model: captures
    grid.displaced: Transition { NumberAnimation { properties: "x,y"; duration: Theme.slide; easing.type: Easing.InOutCubic } }
    grid.delegate: Item {
        id: cell
        required property var rec
        width: page.grid.cellWidth
        height: page.grid.cellHeight
        CaptureCard {
            id: card
            width: parent.width - 18
            height: parent.height - 18
            rec: cell.rec
            opacity: page.dragId === cell.rec.id ? 0.25 : 1
            selected: page.selected === cell.rec.id
        }
        DragArea {
            anchors.fill: card
            space: page
            onStarted: p => { page.dragRec = cell.rec; page.dragId = cell.rec.id; ghost.follow(p) }
            onCarriedTo: p => ghost.follow(p)
            onDropped: cancelled => {
                const id = page.dragId, to = page.over
                page.dragId = page.over = ""
                if (!cancelled && to)
                    page.file(id, to)
            }
            onTapped: { page.forceActiveFocus(); page.selected = page.selected === cell.rec.id ? "" : cell.rec.id }
            onDoubleClicked: Ui.open("CaptureDialog", { recordId: cell.rec.id })
        }
        IconBtn {
            x: card.width - width - 6
            y: 8
            glyph: "trash"; tip: "Delete"; size: 14; tint: Theme.text3
            onClicked: Ui.removeWithUndo(cell.rec.id, "Capture")
        }
    }
    slots.model: projects.count + 1
    slots.delegate: InboxSlotForm {
        required property int index
        readonly property string target: project.id ?? "new"
        height: page.strip.height
        project: Workspace.live.get(projects.at(index).id ?? "")
        status: Theme.status(project.status)
        ideaColor: Theme.idea
        hot: page.over === target
        dropText: "Drop → " + Theme.type(page.dragRec?.type).title
        mouse.onClicked: page.selected ? page.file(page.selected, target)
                         : project.id ? Ui.openProject(project.id) : Ui.open("ProjectDialog", { status: "idea" })
    }
    CaptureCard {
        id: ghost
        function follow(p) {
            page.over = page.slotAt(p)
            x = p.x - width / 2
            y = page.over ? p.y - height - 4 : p.y - 24
        }
        visible: page.dragId !== ""
        z: 5
        width: 280
        height: 140
        rec: page.dragRec ?? ({})
        lifted: true
        transformOrigin: Item.Bottom
        rotation: 2.5
        scale: page.over ? 0.5 : 1
        Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
    }
}
