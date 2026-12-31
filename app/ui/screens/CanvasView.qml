import QtQuick

// The pen and the mouse draw. The pen's back end, the right button and the eraser erase. A finger, the
// middle button, Space and the hand move around; a pinch and Ctrl + wheel zoom. While the pen is near
// the screen, touches are taken for the hand resting on it and do nothing. The eraser takes away only
// what it goes over.
// The Pen is the pen's own mode: its tip draws, its back end erases, and touching the canvas with its side
// button held turns smart drawing on or off, where shapes come out clean and writing becomes text.
// Shapes draws the shape chosen in its menu from corner to corner, or cleans up one drawn by hand. Write turns handwriting into text a moment after the pen lifts
// (Windows only, where its handwriting recognizer is). Text types new text, or changes text. Zone draws
// named areas, like pages, and moves and resizes them.
CanvasViewForm {
    id: v
    property string projectId
    property bool space: false          // held down: move around
    property point fingerAt
    property real pinchScale: 1
    property double sideButtonAt: 0     // when the pen's side button was last used, in ms
    property string editId: ""          // the text in the editor; "" for new text
    readonly property bool penDown: stylus.active || penNear.hovered

    function isPen(point) {
        return point.device.type === PointerDevice.Stylus || point.device.type === PointerDevice.Airbrush
    }
    function action(point) {
        if (space || Ui.sketchTool === "hand" || (point.pressedButtons & Qt.MiddleButton))
            return "pan"
        if (Ui.sketchTool === "eraser" || (point.pressedButtons & Qt.RightButton) || point.device.pointerType === PointerDevice.Eraser)
            return "erase"
        return "draw"
    }
    // The buttons lie over the canvas, and a press on them reaches it too: that must not draw.
    function onButtons(at) {
        return [toolBar, zoomBar, zoneRow, shapeMenu].some(bar => bar.visible && bar.contains(board.mapToItem(bar, at)))
    }
    function pick(tool) {
        finishText()
        choosingShape = false
        Ui.sketchTool = tool
        keys.forceActiveFocus()
    }
    function setSmart(on) {
        pick("pen")
        Ui.sketchSmart = on
        Ui.toast(!on ? "Smart pen off: it draws freely." : board.canWrite ? "Smart pen on: shapes come out clean, writing becomes text."
                                                                          : "Smart pen on: shapes come out clean.", null)
    }
    function toggleSmart() {
        setSmart(Ui.sketchTool !== "pen" || !Ui.sketchSmart)
    }
    // The pen's side button only switches, it does not draw. Windows can send it once more as a right click.
    function sideButton(point) {
        if (!(point.pressedButtons & Qt.RightButton) || point.device.pointerType === PointerDevice.Eraser)
            return false
        const again = Date.now() - sideButtonAt < 500
        if (!isPen(point))
            return again
        sideButtonAt = Date.now()
        if (!again)
            toggleSmart()
        return true
    }
    function startText(at) {
        if (editor.visible && at.x >= editor.x - 4 && at.x <= editor.x + editor.width + 4 && at.y >= editor.y - 4 && at.y <= editor.y + editor.height + 4)
            return // in the box being typed in: the box moves its cursor itself
        finishText()
        openEditor(board.textAt(at), at)
    }
    function renameZone(id) {
        finishText()
        openEditor(board.textOf(id), Qt.point(0, 0))
        editor.selectAll()
    }
    function openEditor(hit, at) {
        editId = hit.id ?? ""
        editor.x = hit.id ? hit.x : at.x
        editor.y = hit.id ? hit.y : at.y - board.textPixelSize() / 2
        editor.font.pixelSize = Math.max(1, Math.round(hit.id ? hit.pixelSize : board.textPixelSize()))
        editor.color = board.colors[hit.id ? hit.color : Ui.sketchColor] ?? Theme.text
        editor.text = hit.text ?? ""
        board.editing = editId
        editor.visible = true
        editor.forceActiveFocus()
        editor.cursorPosition = editor.length
    }
    function finishText() {
        if (!editor.visible)
            return
        editor.visible = false // first, so losing the focus below does not finish it twice
        board.setText(editId, Qt.point(editor.x, editor.y), editor.text)
        board.editing = ""
        editId = ""
        keys.forceActiveFocus()
    }
    function delta(to) {
        const d = Qt.point(to.x - fingerAt.x, to.y - fingerAt.y)
        fingerAt = to
        return d
    }

    board.project: projectId
    board.tool: Ui.sketchTool === "pen" && Ui.sketchSmart ? "smart" : Ui.sketchTool
    board.shape: Ui.sketchShape
    board.even: (stylus.point.modifiers & Qt.ShiftModifier) !== 0
    smart: Ui.sketchSmart
    shapeGlyph: Ui.sketchShape === "free" ? "shapes" : Ui.sketchShape
    board.color: Ui.sketchColor
    board.size: Ui.sketchSize
    board.colors: ({ ink: Theme.text, blue: Theme.accent, orange: Theme.orange, red: Theme.danger, green: Theme.ok, purple: Theme.idea })
    board.paper: Theme.bg
    board.grid: Theme.grid
    board.gridMajor: Theme.gridMajor
    board.font: Theme.font
    board.onViewChanged: finishText()
    board.onNotice: message => Ui.toast(message, null)
    board.onRename: id => renameZone(id)
    canWrite: board.canWrite
    compact: board.height < 21 * (pen.implicitHeight + 4) + 40
    status: board.reading ? "Reading your handwriting…" : ""
    tool: Ui.sketchTool
    cursor: space || Ui.sketchTool === "hand" ? Qt.OpenHandCursor : Ui.sketchTool === "text" ? Qt.IBeamCursor : Qt.CrossCursor
    zoomText: Math.round(board.zoom * 100) + "%"
    hint: board.empty ? (Platform.windows ? "Draw with the pen or the mouse." : "Draw with the mouse.")
                        + "\nDraw zones (Z) to give each page its place. The right button erases, the middle button or Space moves around, Ctrl + wheel zooms." : ""

    stylus.onActiveChanged: {
        if (stylus.active) {
            if (onButtons(stylus.point.position))
                return finishText()
            if (choosingShape) { // a press elsewhere only closes the menu
                choosingShape = false
                return
            }
            if (sideButton(stylus.point))
                return
            const what = action(stylus.point)
            if (Ui.sketchTool === "text" && what === "draw")
                return startText(stylus.point.position)
            finishText()
            keys.forceActiveFocus()
            board.begin(stylus.point.position, isPen(stylus.point) ? stylus.point.pressure : -1, what)
        } else {
            board.end()
        }
    }
    stylus.onPointChanged: if (stylus.active) board.move(stylus.point.position, isPen(stylus.point) ? stylus.point.pressure : -1)

    fingers.enabled: !penDown
    fingers.onActiveChanged: fingerAt = fingers.centroid.position
    fingers.onCentroidChanged: if (fingers.active) board.panBy(delta(fingers.centroid.position))
    pinch.enabled: !penDown
    pinch.onActiveChanged: {
        pinchScale = 1
        fingerAt = pinch.centroid.position
    }
    pinch.onActiveScaleChanged: {
        if (!pinch.active)
            return
        board.zoomAt(pinch.centroid.position, pinch.activeScale / pinchScale)
        pinchScale = pinch.activeScale
    }
    pinch.onCentroidChanged: if (pinch.active) board.panBy(delta(pinch.centroid.position))
    wheel.onWheel: event => {
        const d = event.pixelDelta.x !== 0 || event.pixelDelta.y !== 0 ? event.pixelDelta : Qt.point(event.angleDelta.x / 2, event.angleDelta.y / 2)
        if (event.modifiers & Qt.ControlModifier)
            board.zoomAt(wheel.point.position, Math.pow(1.0015, event.angleDelta.y))
        else if (event.modifiers & Qt.ShiftModifier)
            board.panBy(Qt.point(d.y, 0))
        else
            board.panBy(d)
    }

    pen.onClicked: pick("pen")
    marker.onClicked: pick("highlighter")
    smartPen.onClicked: toggleSmart()
    shapes.onClicked: {
        const open = Ui.sketchTool === "shapes" && !choosingShape
        pick("shapes")
        choosingShape = open
    }
    shapes.onPressAndHold: {
        pick("shapes")
        choosingShape = true
    }
    shapeKinds.model: [
        { key: "free", glyph: "shapes", title: "Free: draw it by hand, it snaps to the shape it looks like" },
        { key: "rectangle", glyph: "rectangle", title: "Rectangle. Shift makes a square" },
        { key: "ellipse", glyph: "ellipse", title: "Circle or ellipse. Shift makes a circle" },
        { key: "triangle", glyph: "triangle", title: "Triangle" },
        { key: "diamond", glyph: "diamond", title: "Diamond" },
        { key: "line", glyph: "line", title: "Line. Shift keeps it level, upright or diagonal" },
        { key: "arrow", glyph: "arrow", title: "Arrow. Shift keeps it level, upright or diagonal" }
    ]
    shapeKinds.delegate: IconBtn {
        required property var modelData
        objectName: "shape-" + modelData.key
        glyph: modelData.glyph
        tip: modelData.title
        on: Ui.sketchShape === modelData.key
        onClicked: {
            Ui.sketchShape = modelData.key
            v.pick("shapes")
        }
    }
    write.onClicked: pick("write")
    typeTool.onClicked: pick("text")
    zoneTool.onClicked: pick("zone")
    editor.onDone: finishText()
    eraser.onClicked: pick("eraser")
    hand.onClicked: pick("hand")
    undo.enabled: board.canUndo
    undo.onClicked: board.undo()
    redo.enabled: board.canRedo
    redo.onClicked: board.redo()
    zoomOut.onClicked: board.zoomBy(0.8)
    zoomIn.onClicked: board.zoomBy(1.25)
    fitAll.onClicked: board.fit()

    colors.model: [
        { key: "ink", title: "Ink" }, { key: "blue", title: "Blue" }, { key: "orange", title: "Orange" },
        { key: "red", title: "Red" }, { key: "green", title: "Green" }, { key: "purple", title: "Purple" }
    ]
    colors.delegate: Item {
        id: swatch
        objectName: "color-" + modelData.key
        required property var modelData
        readonly property bool chosen: Ui.sketchColor === modelData.key
        width: v.pen.width
        height: v.pen.width
        Rectangle {
            anchors.centerIn: parent
            width: 22; height: 22; radius: 11
            color: "transparent"
            border.color: Theme.accent
            border.width: swatch.chosen ? 2 : 0
        }
        Rectangle {
            anchors.centerIn: parent
            width: 14; height: 14; radius: 7
            color: v.board.colors[swatch.modelData.key]
            border.color: Theme.border
            scale: hover.hovered ? 1.15 : 1
            Behavior on scale { NumberAnimation { duration: Theme.quick } }
        }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler {
            onTapped: {
                Ui.sketchColor = swatch.modelData.key
                if (Ui.sketchTool === "eraser" || Ui.sketchTool === "hand")
                    Ui.sketchTool = "pen"
                keys.forceActiveFocus()
            }
        }
        Tip { text: swatch.modelData.title; visible: hover.hovered }
    }
    zones.model: board.zones
    zones.delegate: Btn {
        required property var modelData
        text: modelData.title
        textSize: Theme.small
        implicitHeight: Theme.touch ? 40 : 28
        onClicked: {
            board.showZone(modelData.id)
            keys.forceActiveFocus()
        }
    }
    sizes.model: [1, 2, 3]
    sizes.delegate: Item {
        id: dot
        required property int modelData
        readonly property bool chosen: Ui.sketchSize === modelData
        width: v.pen.width
        height: v.pen.width
        Rectangle {
            anchors.centerIn: parent
            width: 4 + 4 * dot.modelData; height: width; radius: width / 2
            color: dot.chosen ? Theme.accent : Theme.text3
        }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
        TapHandler {
            onTapped: {
                Ui.sketchSize = dot.modelData
                keys.forceActiveFocus()
            }
        }
    }

    // Takes the keys while the canvas is in use.
    Item {
        id: keys
        Keys.onPressed: e => {
            const ctrl = (e.modifiers & Qt.ControlModifier) !== 0
            e.accepted = true
            if (e.key === Qt.Key_Space)
                v.space = true
            else if (e.matches(StandardKey.Redo) || (ctrl && (e.modifiers & Qt.ShiftModifier) && e.key === Qt.Key_Z))
                board.redo()
            else if (e.matches(StandardKey.Undo))
                board.undo()
            else if (e.matches(StandardKey.ZoomIn) || (ctrl && e.key === Qt.Key_Equal))
                board.zoomBy(1.25)
            else if (e.matches(StandardKey.ZoomOut))
                board.zoomBy(0.8)
            else if (ctrl && e.key === Qt.Key_0)
                board.fit()
            else if (ctrl || e.modifiers & Qt.AltModifier)
                e.accepted = false
            else if (e.key === Qt.Key_P)
                v.pick("pen")
            else if (e.key === Qt.Key_D)
                v.toggleSmart()
            else if (e.key === Qt.Key_Escape && v.choosingShape)
                v.choosingShape = false
            else if (e.key === Qt.Key_H)
                v.pick("highlighter")
            else if (e.key === Qt.Key_E)
                v.pick("eraser")
            else if (e.key === Qt.Key_S)
                v.pick("shapes")
            else if (e.key === Qt.Key_W && board.canWrite)
                v.pick("write")
            else if (e.key === Qt.Key_T)
                v.pick("text")
            else if (e.key === Qt.Key_Z)
                v.pick("zone")
            else
                e.accepted = false
        }
        Keys.onReleased: e => {
            if (e.key === Qt.Key_Space && !e.isAutoRepeat)
                v.space = false
        }
        onActiveFocusChanged: if (!activeFocus) v.space = false
    }
    Component.onCompleted: keys.forceActiveFocus()
}
