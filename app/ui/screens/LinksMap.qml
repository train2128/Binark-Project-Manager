import QtQuick
import QtQuick.Shapes

// Projects as nodes. Drag a node to arrange it; drag from its dot to another to link them.
Rectangle {
    id: map
    radius: Theme.panelRadius
    color: Qt.alpha(Theme.column, 0.5)
    border.color: Theme.border
    clip: true
    property var nodes: ({})
    property int tick: 0            // goes up when a node moves, so the lines follow
    property string linkFrom: ""
    property string linkTo: ""
    property point end
    readonly property var fromNode: nodes[linkFrom] ?? null
    function nodeAt(x, y) {
        for (const id in nodes) {
            const n = nodes[id]
            if (id !== linkFrom && x > n.x && x < n.x + n.width && y > n.y && y < n.y + n.height)
                return id
        }
        return ""
    }
    RecordModel { id: projects; query: "openProjects" }
    RecordModel { id: links; query: "links" }
    Txt {
        anchors { left: parent.left; bottom: parent.bottom; margins: 14 }
        text: "Click a project to open it, hold it to move it. Drag from its dot onto another project to link them."
        color: Theme.text3
        size: Theme.small
    }
    Repeater {
        model: links
        MapLinkForm {
            required property var rec
            readonly property var a: map.tick >= 0 ? map.nodes[rec.a] ?? null : null
            readonly property var b: map.tick >= 0 ? map.nodes[rec.b] ?? null : null
            visible: !!a && !!b
            twoWay: !!rec.twoWay
            note: rec.note || "linked"
            x1: a ? a.x + a.width / 2 : 0
            y1: a ? a.y + a.height / 2 : 0
            x2: b ? b.x + b.width / 2 : 0
            y2: b ? b.y + b.height / 2 : 0
            tap.onTapped: Ui.open("LinkDialog", { recordId: rec.id })
        }
    }
    Shape { // the link being drawn
        visible: map.linkFrom !== ""
        ShapePath {
            strokeColor: Theme.accent; strokeWidth: 2; strokeStyle: ShapePath.DashLine; fillColor: "transparent"
            startX: map.fromNode ? map.fromNode.x + map.fromNode.width : 0
            startY: map.fromNode ? map.fromNode.y + map.fromNode.height / 2 : 0
            PathLine { x: map.end.x; y: map.end.y }
        }
    }
    Repeater {
        model: projects
        MapNodeForm {
            id: node
            required property var rec
            required property int index
            readonly property int perRow: Math.max(1, Math.floor((map.width - 40) / 300))
            readonly property real roomX: Math.max(1, map.width - width)
            readonly property real roomY: Math.max(1, map.height - height)
            // Stored as fractions, so the layout fits any window size.
            function place() {
                x = Qt.binding(() => (rec.mapX ?? ((index % perRow) * 300 + 50) / roomX) * roomX)
                y = Qt.binding(() => (rec.mapY ?? (Math.floor(index / perRow) * 190 + 40 + (index % perRow % 2) * 80) / roomY) * roomY)
            }
            name: rec.name
            about: (rec.code ?? "") + " · " + Theme.status(rec.status).title
            tint: Theme.status(rec.status).color
            chosen: map.linkTo === rec.id || hand.dragging
            hot: over.hovered
            HoverHandler { id: over }
            Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
            onXChanged: map.tick++
            onYChanged: map.tick++
            Component.onCompleted: { place(); map.nodes[rec.id] = node; map.tick++ }
            Component.onDestruction: { if (map.nodes[rec?.id] === node) delete map.nodes[rec.id]; map.tick++ }

            hand.space: map
            hand.onCarriedTo: p => {
                x = Math.max(0, Math.min(roomX, p.x - hand.grip.x))
                y = Math.max(0, Math.min(roomY, p.y - hand.grip.y))
            }
            hand.onDropped: {
                Workspace.update(rec.id, { mapX: x / roomX, mapY: y / roomY })
                place()
            }
            hand.onTapped: Ui.openProject(rec.id)

            plug.onPressed: m => { map.end = plug.mapToItem(map, m.x, m.y); map.linkFrom = rec.id }
            plug.onPositionChanged: m => { map.end = plug.mapToItem(map, m.x, m.y); map.linkTo = map.nodeAt(map.end.x, map.end.y) }
            plug.onCanceled: map.linkFrom = map.linkTo = ""
            plug.onReleased: {
                const from = map.linkFrom, to = map.linkTo
                map.linkFrom = map.linkTo = ""
                if (to)
                    Ui.open("LinkDialog", { from: from, to: to })
            }
        }
    }
}
