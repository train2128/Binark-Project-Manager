import QtQuick
import QtQuick.Shapes

// A curve between two cards on the board, with a round handle in the middle.
Item {
    property bool twoWay: true
    property string note
    property bool same: false       // both cards are in one column
    property real x1: 0
    property real y1: 0
    property real x2: 0
    property real y2: 0
    property real bend: same ? -22 : Math.max(24, (x2 - x1) / 2)
    property alias handle: handle
    property alias tap: tap
    Shape {
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.accent
            strokeWidth: 2
            fillColor: "transparent"
            strokeStyle: twoWay ? ShapePath.SolidLine : ShapePath.DashLine
            dashPattern: [3, 2]
            startX: x1; startY: y1
            PathCubic {
                x: x2; y: y2
                control1X: x1 + bend; control1Y: y1
                control2X: same ? x2 + bend : x2 - bend; control2Y: y2
            }
        }
    }
    Dot { x: x1 - 4; y: y1 - 4; color: Theme.accent }
    Dot { x: x2 - 4; y: y2 - 4; color: Theme.accent }
    Dot {
        id: handle
        size: 20
        x: (same ? x1 - 16 : (x1 + x2) / 2) - 10
        y: (y1 + y2) / 2 - 10
        color: Theme.card
        border.color: Theme.accent
        border.width: 1.5
        Icon { anchors.centerIn: parent; name: "link"; size: 12; color: Theme.accent }
        Hover { id: over }
        TapHandler { id: tap }
        Tip { visible: over.hovered; text: note; delay: 100 }
    }
}
