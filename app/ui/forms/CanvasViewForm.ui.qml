import QtQuick

// A project's canvas: the drawing tools on the left, the zoom at the bottom right.
Card {
    id: f
    property string tool
    property string hint
    property string zoomText
    property string status
    property bool canWrite: false
    property bool smart: false
    property bool choosingShape: false
    property string shapeGlyph: "shapes"
    property bool compact: false
    property int cursor: Qt.CrossCursor
    property alias board: board
    property alias toolBar: toolBar
    property alias zoneRow: zoneRow
    property alias zoomBar: zoomBar
    property alias stylus: stylus
    property alias penNear: penNear
    property alias fingers: fingers
    property alias pinch: pinch
    property alias wheel: wheel
    property alias pen: pen
    property alias smartPen: smartPen
    property alias marker: marker
    property alias shapeMenu: shapeMenu
    property alias shapeKinds: shapeKinds
    property alias shapes: shapes
    property alias write: write
    property alias typeTool: typeTool
    property alias zoneTool: zoneTool
    property alias zones: zones
    property alias editor: editor
    property alias eraser: eraser
    property alias hand: hand
    property alias colors: colors
    property alias sizes: sizes
    property alias undo: undo
    property alias redo: redo
    property alias zoomOut: zoomOut
    property alias zoomIn: zoomIn
    property alias fitAll: fitAll
    radius: 12
    SketchCanvas {
        id: board
        objectName: "canvas"
        anchors { fill: parent; margins: 1 }
        // The pen and the mouse draw, erase or move around.
        PointHandler {
            id: stylus
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad | PointerDevice.Stylus | PointerDevice.Airbrush
            acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        }
        HoverHandler { id: penNear; acceptedDevices: PointerDevice.Stylus | PointerDevice.Airbrush }
        HoverHandler { cursorShape: f.cursor }
        // Fingers move around and zoom; they never draw.
        DragHandler { id: fingers; target: null; acceptedDevices: PointerDevice.TouchScreen; maximumPointCount: 1 }
        PinchHandler { id: pinch; target: null; acceptedDevices: PointerDevice.TouchScreen }
        WheelHandler { id: wheel; target: null; acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad }
        // Types new text, or changes text that is there, where the Text tool touched.
        CanvasText { id: editor; objectName: "canvasText" }
    }
    Txt {
        visible: hint !== ""
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent.width - 140)
        text: hint
        color: Theme.text3
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }
    Rectangle {
        id: toolBar
        x: 10; y: 10
        width: tools.implicitWidth + 12
        height: tools.implicitHeight + 12
        radius: 10
        color: Theme.card
        border.color: Theme.border
        // One column, or two where the window is too low for all of it.
        Column {
            id: tools
            x: 6; y: 6
            spacing: 4
            Grid {
                id: drawing
                columns: compact ? 2 : 1
                spacing: 4
                IconBtn { id: pen; objectName: "toolPen"; glyph: "pen"; tip: "Pen (P). Its back end erases, and its side button turns smart drawing on and off"; on: tool === "pen" }
                IconBtn { id: smartPen; objectName: "toolSmart"; glyph: "smart"; tip: "Smart pen (D): shapes come out clean and writing becomes text"; on: smart && tool === "pen" }
                IconBtn { id: marker; objectName: "toolHighlighter"; glyph: "highlighter"; tip: "Highlighter (H)"; on: tool === "highlighter" }
                IconBtn { id: shapes; objectName: "toolShapes"; glyph: shapeGlyph; tip: choosingShape ? "" : "Shapes (S). Hold, or press again, to choose one"; on: tool === "shapes"
                    // A mark in the corner: there is more behind it.
                    Rectangle { anchors { right: parent.right; bottom: parent.bottom; margins: 4 } width: 4; height: 4; radius: 2; color: Theme.text3 }
                }
                IconBtn { id: write; objectName: "toolWrite"; visible: canWrite; glyph: "write"; tip: "Write (W): handwriting becomes text when you pause"; on: tool === "write" }
                IconBtn { id: typeTool; objectName: "toolText"; glyph: "text"; tip: "Text (T): touch to type, or to change text"; on: tool === "text" }
                IconBtn { id: zoneTool; objectName: "toolZone"; glyph: "zone"; tip: "Zones (Z): draw a rectangle to make a page. Drag its name to move it with all that is in it"; on: tool === "zone" }
                IconBtn { id: eraser; objectName: "toolEraser"; glyph: "eraser"; tip: "Eraser (E): takes away what it goes over. The mouse's right button and the pen's back end erase too."; on: tool === "eraser" }
                IconBtn { id: hand; objectName: "toolHand"; glyph: "hand"; tip: "Move around (Space). A finger or the middle button moves too."; on: tool === "hand" }
            }
            Line { width: drawing.width }
            Grid { columns: compact ? 2 : 1; spacing: 4; Repeater { id: colors } }
            Line { width: drawing.width }
            Grid { columns: compact ? 2 : 1; spacing: 4; Repeater { id: sizes } }
            Line { width: drawing.width }
            Grid {
                columns: compact ? 2 : 1
                spacing: 4
                IconBtn { id: undo; objectName: "canvasUndo"; glyph: "undo"; tip: "Undo (Ctrl+Z)" }
                IconBtn { id: redo; objectName: "canvasRedo"; glyph: "redo"; tip: "Redo (Ctrl+Shift+Z)" }
            }
        }
    }
    // The shapes to choose from, next to their button.
    Rectangle {
        id: shapeMenu
        objectName: "shapeMenu"
        visible: choosingShape
        z: 1
        x: toolBar.x + toolBar.width + 6
        y: toolBar.y + tools.y + shapes.y - 6
        width: shapeRow.implicitWidth + 12
        height: shapeRow.implicitHeight + 12
        radius: 10
        color: Theme.card
        border.color: Theme.borderStrong
        Row { id: shapeRow; x: 6; y: 6; spacing: 4; Repeater { id: shapeKinds } }
    }
    // The zones, to go straight to one.
    Flickable {
        visible: zones.count > 0
        anchors { left: toolBar.right; right: parent.right; top: parent.top; margins: 10 }
        height: zoneRow.implicitHeight
        contentWidth: zoneRow.implicitWidth
        clip: true
        Row { id: zoneRow; spacing: 6; Repeater { id: zones } }
    }
    Rectangle {
        visible: status !== ""
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 14 }
        width: statusText.implicitWidth + 24
        height: statusText.implicitHeight + 12
        radius: height / 2
        color: Theme.card
        border.color: Theme.border
        Txt { id: statusText; anchors.centerIn: parent; text: status; size: Theme.small; color: Theme.text2 }
    }
    Rectangle {
        id: zoomBar
        objectName: "canvasZoom"
        anchors { right: parent.right; bottom: parent.bottom; margins: 10 }
        width: zoomRow.implicitWidth + 8
        height: zoomRow.implicitHeight + 8
        radius: 10
        color: Theme.card
        border.color: Theme.border
        Row {
            id: zoomRow
            x: 4; y: 4
            spacing: 2
            IconBtn { id: zoomOut; glyph: "minus"; tip: "Zoom out (Ctrl+-)" }
            Txt {
                width: 46
                height: zoomOut.height
                text: zoomText
                mono: true
                size: Theme.small
                color: Theme.text2
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            IconBtn { id: zoomIn; glyph: "plus"; tip: "Zoom in (Ctrl++)" }
            Btn { id: fitAll; text: "Fit"; look: "ghost"; textSize: Theme.small; implicitHeight: zoomOut.height; implicitWidth: 44 }
        }
    }
}
