import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

// Columns of cards that can be dragged to reorder or to change column. Used by the project
// board (columns are statuses) and the tracker (columns are work states).
Item {
    id: kb
    property string query            // the cards, by query name
    property var where: ({})
    property string group            // the field a column stands for
    property var columns: []        // [{key, title, color?, weight?}]
    function column(key) {
        for (let i = 0; i < cols.count; i++) {
            if (cols.itemAt(i).modelData.key === key)
                return cols.itemAt(i)
        }
        return null
    }
    property bool headerIcons: false
    property string addText: ""     // when set, shown under the last card
    property Component card
    signal opened(string id)
    signal addTo(string key)
    signal moved(string id, string from, string to)
    // Somewhere else a card can be dropped, such as the Archive button.
    property Item dropTarget: null
    property bool overTarget: false
    signal droppedOnTarget(string id)

    // Where each card is right now, for drawing links between them.
    property var cells: ({})
    property int layoutTick: 0
    function touch() { Qt.callLater(bump) }
    function bump() { layoutTick++ }
    function cardRect(id) {
        const c = cells[id]
        if (!c || !c.visible)
            return null
        const p = c.mapToItem(kb, 0, 0), top = c.listTop()
        const y = p.y, h = c.height - 10
        if (y + h / 2 < top || y + h / 2 > top + c.listHeight())
            return null
        return { x: p.x, y: y, w: c.width, h: h, column: c.columnIndex }
    }

    property string dragId: ""
    property var dragRec: null
    property string dragFrom: ""
    property real dragHeight: 0
    property string overKey: ""
    property string overBefore: ""  // the card the dragged one would land above; "" is the end
    property bool dropping: false

    function startDrag(cell, x, y) {
        const p = cell.mapToItem(kb, 0, 0)
        ghost.grabX = x - p.x
        ghost.grabY = y - p.y
        ghost.width = cell.width
        dragHeight = cell.height - 10
        dragRec = cell.rec
        dragFrom = cell.columnKey
        ghost.x = p.x
        ghost.y = p.y
        dragId = cell.recId
        moveDrag(x, y)
    }
    function moveDrag(x, y) {
        ghost.x = x - ghost.grabX
        ghost.y = y - ghost.grabY
        overTarget = !!dropTarget && dropTarget.contains(dropTarget.mapFromItem(kb, x, y))
        if (overTarget) {
            overKey = ""
            return
        }
        for (let i = 0; i < cols.count; i++) {
            const c = cols.itemAt(i), p = c.mapToItem(kb, 0, 0)
            if (x >= p.x - 11 && x < p.x + c.width + 11) {
                overKey = c.modelData.key
                overBefore = c.cardBelow(y)
                return
            }
        }
    }
    function endDrag(cancel) {
        if (!dragId || dropping)
            return
        dropping = true
        if (overTarget && !cancel) {
            const p = dropTarget.mapToItem(kb, dropTarget.width / 2, dropTarget.height / 2)
            settleX.to = p.x - ghost.width / 2
            settleY.to = p.y - ghost.height / 2
            settle.cancelled = false
            return settle.start()
        }
        overTarget = false
        if (!cancel && !overKey)
            cancel = true
        const target = column(cancel ? dragFrom : overKey)
        if (cancel)
            overKey = ""
        const p = target.slotPosition(cancel ? "" : overBefore)
        settleX.to = p.x
        settleY.to = p.y
        settle.cancelled = cancel
        settle.start()
    }
    function finishDrag(cancelled) {
        const id = dragId, from = dragFrom, to = overKey, away = overTarget
        if (!cancelled && to) {
            Workspace.update(id, { order: column(to).orderBefore(overBefore), [group]: to })
        }
        dragId = ""
        dragRec = null
        overKey = ""
        overBefore = ""
        dropping = false
        overTarget = false
        if (away)
            return droppedOnTarget(id)
        if (!cancelled && to && from !== to)
            moved(id, from, to)
    }

    RowLayout {
        anchors.fill: parent
        spacing: 22
        Repeater {
            id: cols
            model: kb.columns
            KanbanColumnForm {
                id: col
                required property var modelData
                required property int index
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 100 * (modelData.weight ?? 1)
                info: modelData
                icons: kb.headerIcons
                count: cards.count
                target: kb.overKey === modelData.key && kb.dragId !== ""
                atEnd: target && kb.overBefore === ""
                slotHeight: kb.dragHeight
                slotY: !target || kb.dropping ? 0 : mapFromItem(kb, 0, slotPosition(kb.overBefore).y).y
                add.onClicked: kb.addTo(modelData.key)

                // Walks the cards from the top until visit(card, top) says stop. Returns where it stopped.
                // Heights are summed without the drop gap, so the answer does not flicker as the gap opens.
                function walk(visit) {
                    let top = list.mapToItem(kb, 0, 0).y - list.contentY
                    for (let i = 0; i < list.count; i++) {
                        const c = list.itemAtIndex(i)
                        if (!c || c.recId === kb.dragId)
                            continue
                        if (visit(c, top))
                            return { id: c.recId, top: top }
                        top += c.cardHeight + 10
                    }
                    return { id: "", top: top }
                }
                function cardBelow(y) {
                    return walk((c, top) => y < top + c.cardHeight / 2 + 5).id
                }
                function slotPosition(before) {
                    const p = list.mapToItem(kb, 0, 0)
                    return { x: p.x, y: Math.min(walk(c => c.recId === before).top, p.y + list.height - 40) }
                }
                function orderBefore(before) {
                    let previous = null
                    for (let i = 0; i < cards.count; i++) {
                        const r = cards.at(i)
                        if (r.id === kb.dragId)
                            continue
                        if (r.id === before)
                            return previous === null ? r.order - 1 : (previous + r.order) / 2
                        previous = r.order
                    }
                    return previous === null ? 1 : previous + 1
                }

                RecordModel { id: cards; query: kb.query; where: Object.assign({ [kb.group]: col.modelData.key }, kb.where) }
                list.model: cards
                list.onContentYChanged: kb.touch()
                list.onHeightChanged: kb.touch()
                list.footer: Item {
                    width: col.list.width
                    height: (kb.addText ? 34 : 6) + (col.atEnd ? kb.dragHeight + 10 : 0)
                    Btn {
                        visible: kb.addText !== ""
                        look: "ghost"; glyph: "plus"; text: kb.addText
                        implicitHeight: 30
                        anchors.bottom: parent.bottom
                        onClicked: kb.addTo(col.modelData.key)
                    }
                }
                list.delegate: Item {
                    id: cell
                    required property string recId
                    required property var rec
                    readonly property string columnKey: col.modelData.key
                    readonly property int columnIndex: col.index
                    readonly property real cardHeight: holder.height
                    readonly property bool dragged: kb.dragId === recId
                    property real gap: col.target && kb.overBefore === recId ? kb.dragHeight + 10 : 0
                    Behavior on gap { enabled: kb.dragId !== "" && !kb.dropping; NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
                    function listTop() { return col.list.mapToItem(kb, 0, 0).y }
                    function listHeight() { return col.list.height }
                    width: ListView.view.width
                    height: dragged ? 0 : holder.height + 10 + gap
                    opacity: dragged ? 0 : 1
                    onYChanged: kb.touch()
                    onHeightChanged: kb.touch()
                    onWidthChanged: kb.touch()
                    Component.onCompleted: { kb.cells[recId] = cell; kb.touch() }
                    Component.onDestruction: {
                        if (kb.cells[recId] === cell)
                            delete kb.cells[recId]
                        kb.touch()
                    }
                    DragArea {
                        y: cell.gap
                        width: parent.width
                        height: holder.height
                        space: kb
                        free: kb.dragId === ""
                        onStarted: p => kb.startDrag(cell, p.x, p.y)
                        onCarriedTo: p => kb.moveDrag(p.x, p.y)
                        onDropped: cancelled => kb.endDrag(cancelled)
                        onTapped: kb.opened(cell.recId)
                    }
                    Loader {
                        id: holder
                        y: cell.gap
                        width: parent.width
                        sourceComponent: kb.card
                        onLoaded: item.rec = Qt.binding(() => cell.rec)
                    }
                }
            }
        }
    }
    Loader {
        id: ghost
        property real grabX
        property real grabY
        active: kb.dragId !== ""
        z: 10
        sourceComponent: kb.card
        onLoaded: { item.rec = kb.dragRec; item.lifted = true }
        rotation: active && !kb.dropping ? 2.5 : 0
        scale: !active ? 1 : kb.dropping ? (kb.overTarget ? 0.2 : 1) : kb.overTarget ? 0.6 : 1.04
        opacity: kb.dropping && kb.overTarget ? 0 : 1
        Behavior on opacity { enabled: kb.dropping; NumberAnimation { duration: 200 } }
        Behavior on rotation { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    }
    ParallelAnimation {
        id: settle
        property bool cancelled
        NumberAnimation { id: settleX; target: ghost; property: "x"; duration: 200; easing.type: Easing.OutCubic }
        NumberAnimation { id: settleY; target: ghost; property: "y"; duration: 240; easing.type: Easing.OutBack; easing.overshoot: 1.2 }
        onFinished: kb.finishDrag(cancelled)
    }
}
