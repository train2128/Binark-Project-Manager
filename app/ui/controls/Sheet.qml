import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

// Base for dialogs: a title, the form inside, and the buttons underneath.
Popup {
    id: s
    property string title
    property string acceptText: "Save"
    property string acceptLook: "primary"
    property string removeText: ""
    property bool canAccept: true
    property bool cancellable: true
    property string problem: ""
    default property alias form: body.data
    signal accepted()
    signal removed()

    function accept() {
        if (canAccept)
            accepted()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(560, parent ? parent.width - 40 : 560)
    // Never taller than the window: the form scrolls instead, so its top and buttons stay in reach.
    height: Math.min(implicitHeight, parent ? parent.height - 40 : implicitHeight)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape
    Overlay.modal: Rectangle { color: Theme.veil }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.quick; easing.type: Easing.OutCubic }
        NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: Theme.quick; easing.type: Easing.OutCubic }
    }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: 100 } }
    background: Card { radius: 14; lifted: true }
    contentItem: ColumnLayout {
        spacing: 0
        Keys.onReturnPressed: s.accept()
        Keys.onEnterPressed: s.accept()
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 20
            Layout.bottomMargin: 8
            Txt { text: s.title; size: Theme.heading; bold: true; Layout.fillWidth: true }
            IconBtn { glyph: "x"; tip: "Close"; onClicked: s.close() }
        }
        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: body.implicitHeight
            Layout.minimumHeight: Math.min(body.implicitHeight, 120)
            contentHeight: body.implicitHeight
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            clip: interactive
            ScrollBar.vertical: ScrollBar { policy: scroller.interactive ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }
            ColumnLayout {
                id: body
                x: 20
                width: scroller.width - 40
                spacing: 12
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 20
            spacing: 8
            Btn {
                visible: s.removeText !== ""
                text: s.removeText; glyph: "trash"; look: "ghost"
                onClicked: s.removed()
            }
            Txt { text: s.problem; color: Theme.danger; Layout.fillWidth: true; size: Theme.small; wrapMode: Text.Wrap }
            Btn { visible: s.cancellable; text: "Cancel"; onClicked: s.close() }
            Btn { text: s.acceptText; look: s.acceptLook; enabled: s.canAccept; onClicked: s.accept() }
        }
    }
}
