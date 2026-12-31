import QtQuick
import QtQuick.Controls.Basic

Popup {
    id: t
    property string message
    property var undo: null
    function show(text, action) {
        message = text
        undo = action
        open()
        timer.interval = action ? 7000 : 4500
        timer.restart()
    }
    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: parent.height - height - 28
    z: 100
    padding: 0
    height: 44
    closePolicy: Popup.NoAutoClose
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 180 }
        NumberAnimation { property: "y"; from: t.parent.height - t.height - 8; duration: 180; easing.type: Easing.OutCubic }
    }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: 160 } }
    background: Rectangle { radius: 10; color: Theme.text }
    contentItem: Row {
        leftPadding: 18
        rightPadding: t.undo ? 8 : 18
        height: 44
        spacing: 10
        Txt {
            text: t.message
            color: Theme.textInverse
            width: Math.min(implicitWidth, 620)
            anchors.verticalCenter: parent.verticalCenter
        }
        Btn {
            visible: t.undo !== null
            anchors.verticalCenter: parent.verticalCenter
            text: "Undo"
            implicitHeight: 30
            onClicked: { const f = t.undo; t.close(); f() }
        }
    }
    Timer { id: timer; onTriggered: t.close() }
}
