import QtQuick

// Click to open, hold (or drag with a mouse) to carry. Positions are in `space`.
MouseArea {
    id: d
    property Item space
    property bool free: true            // nothing else is being carried
    property bool touchScrolls: true    // a moving finger scrolls; only holding picks up
    property point grip                 // where it was pressed
    property bool dragging: false
    property bool carried: false        // this press carried something, so it is not a click
    signal started(point at)
    signal carriedTo(point at)
    signal dropped(bool cancelled)
    signal tapped()

    pressAndHoldInterval: 250
    preventStealing: dragging || !touchScrolls
    function begin(m) {
        if (!free || dragging)
            return
        dragging = carried = true
        started(mapToItem(space, m.x, m.y))
    }
    function end(cancelled) {
        if (!dragging)
            return
        dragging = false
        dropped(cancelled)
    }
    onPressed: m => { carried = false; grip = Qt.point(m.x, m.y); forceActiveFocus() }
    onPressAndHold: m => begin(m)
    onPositionChanged: m => {
        if (!dragging && (!touchScrolls || m.source === Qt.MouseEventNotSynthesized)
                && Math.hypot(m.x - grip.x, m.y - grip.y) > 7)
            begin(m)
        if (dragging)
            carriedTo(mapToItem(space, m.x, m.y))
    }
    onReleased: end(false)
    onCanceled: end(true)
    onClicked: if (!carried) tapped()
}
