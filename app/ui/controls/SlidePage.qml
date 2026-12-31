import QtQuick

// A page that fades and slides in from one side.
FocusScope {
    property bool shown: false
    property real from: 50
    width: parent.width
    height: parent.height
    enabled: shown
    visible: opacity > 0
    opacity: shown ? 1 : 0
    x: shown ? 0 : from
    Behavior on opacity { NumberAnimation { duration: 160 } }
    Behavior on x { NumberAnimation { duration: Theme.slide; easing.type: Easing.OutCubic } }
}
