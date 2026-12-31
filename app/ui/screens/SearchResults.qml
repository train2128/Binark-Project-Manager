import QtQuick
import QtQuick.Controls.Basic

Popup {
    id: pop
    property string query
    property int index: 0
    readonly property var hits: Workspace.live.search(query)
    signal chosen()
    // What to show for each kind of record, and where it opens.
    readonly property var kinds: ({
        project: { glyph: "board", title: "name" },
        item: { glyph: "task", title: "title", tab: "tracker" },
        note: { glyph: "note", title: "title", tab: "notes" },
        session: { glyph: "terminal", title: "label" },
        meeting: { glyph: "calendar", title: "summary", tab: "meetings" },
        capture: { glyph: "inbox", title: "text" }
    })
    function place(r) {
        return r.kind === "project" ? r.code + " · " + Theme.status(r.status).title
             : r.kind === "capture" ? "Inbox" : (Workspace.get(r.project).name ?? "No project")
    }
    function step(by) { index = Math.max(0, Math.min(index + by, hits.length - 1)) }
    function choose(i) {
        const r = hits[i]
        if (!r)
            return
        close()
        chosen()
        if (r.kind === "project") {
            Ui.openProject(r.id)
        } else if (r.kind === "capture") {
            Ui.go("inbox")
        } else if (r.kind === "session") {
            Ui.focusId = r.id
            Ui.go("sessions")
        } else {
            Ui.openProject(r.project, kinds[r.kind].tab, r.id)
            if (r.kind === "item")
                Ui.open("ItemDialog", { recordId: r.id })
        }
    }
    width: 440
    x: (parent?.width ?? 0) - width
    padding: 6
    focus: false
    closePolicy: Popup.CloseOnPressOutsideParent | Popup.CloseOnEscape
    background: Card { lifted: true }
    contentItem: Column {
        Txt { visible: pop.hits.length === 0; text: "Nothing found"; color: Theme.text3; padding: 12 }
        Repeater {
            model: pop.hits
            SearchRowForm {
                required property var modelData
                required property int index
                glyph: pop.kinds[modelData.kind].glyph
                title: (modelData[pop.kinds[modelData.kind].title] ?? "").split("\n")[0]
                place: pop.place(modelData)
                current: index === pop.index
                mouse.onEntered: pop.index = index
                mouse.onClicked: pop.choose(index)
            }
        }
    }
}
