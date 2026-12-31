import QtQuick

// Draws the links between project cards on the board.
Item {
    id: o
    required property Kanban board
    RecordModel { id: links; query: "links" }
    Repeater {
        model: links
        LinkLineForm {
            required property var rec
            readonly property var a: o.board.layoutTick >= 0 ? o.board.cardRect(rec.a) : null
            readonly property var b: o.board.layoutTick >= 0 ? o.board.cardRect(rec.b) : null
            readonly property bool flip: !!a && !!b && a.column > b.column
            readonly property var l: flip ? b : a
            readonly property var r: flip ? a : b
            visible: !!a && !!b && !o.board.dragId
            twoWay: !!rec.twoWay
            note: rec.note || "Linked projects"
            same: !!a && !!b && a.column === b.column
            x1: l ? (same ? l.x : l.x + l.w) : 0
            y1: l ? l.y + l.h * 0.5 : 0
            x2: r ? r.x : 0
            y2: r ? r.y + r.h * (same ? 0.5 : 0.3) : 0
            tap.onTapped: Ui.open("LinkDialog", { recordId: rec.id })
        }
    }
}
