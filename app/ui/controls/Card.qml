import QtQuick
import QtQuick.Effects

Rectangle {
    property bool lifted: false
    property bool hot: false            // the pointer is over it
    property color hotColor: Theme.accent
    property real lift: lifted ? 1 : hot ? 0.3 : 0
    Behavior on lift { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutCubic } }
    property real edge: hot && !lifted ? 0.6 : 0
    Behavior on edge { NumberAnimation { duration: Theme.quick } }
    transform: Translate { y: lifted ? 0 : -6 * lift }
    radius: 10
    color: Theme.card
    border.color: Qt.tint(Theme.border, Qt.alpha(hotColor, edge))
    RectangularShadow {
        z: -1
        anchors.fill: parent
        radius: parent.radius
        offset.y: 2 + 8 * parent.lift
        blur: 8 + 20 * parent.lift
        color: Theme.shadow
    }
}
