import QtQuick

// The highlight behind the chosen tab. It slides to the next one when the choice changes.
Rectangle {
    id: g
    property Repeater items         // for tabs made by a Repeater: these, and which one
    property int index: -1
    property int tick: 0            // itemAt() does not announce new items, so count them
    property Item target: tick >= 0 ? items?.itemAt(index) ?? null : null
    Connections {
        target: g.items
        function onItemAdded() { g.tick++ }
        function onItemRemoved() { g.tick++ }
    }
    Component.onCompleted: tick++
    property real x0: 0     // where the row of tabs starts
    property bool ready: false
    visible: target !== null
    x: x0 + (target?.x ?? 0)
    width: target?.width ?? 0
    Behavior on x { enabled: g.ready; NumberAnimation { duration: Theme.slide; easing.type: Easing.OutCubic } }
    Behavior on width { enabled: g.ready; NumberAnimation { duration: Theme.slide; easing.type: Easing.OutCubic } }
    Timer { running: true; interval: 150; onTriggered: g.ready = true } // not while the row is first laid out
}
