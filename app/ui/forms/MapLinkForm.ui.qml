import QtQuick
import QtQuick.Shapes

Item {
    property bool twoWay: true
    property string note
    property real x1: 0
    property real y1: 0
    property real x2: 0
    property real y2: 0
    property alias tap: tap
    Shape {
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.orange; strokeWidth: 2; fillColor: "transparent"
            strokeStyle: twoWay ? ShapePath.SolidLine : ShapePath.DashLine
            dashPattern: [4, 3]
            startX: x1; startY: y1
            PathLine { x: x2; y: y2 }
        }
    }
    Rectangle {
        z: 2
        width: Math.min(230, tag.implicitWidth + 20)
        height: 24
        radius: 12
        x: (x1 + x2 - width) / 2
        y: (y1 + y2 - height) / 2
        color: Theme.card
        border.color: Theme.orange
        Txt { id: tag; x: 10; width: parent.width - 20; height: parent.height; text: (twoWay ? "⇄ " : "→ ") + note; color: Theme.orange; size: Theme.tiny; strong: true }
        Hover {}
        TapHandler { id: tap }
    }
}
