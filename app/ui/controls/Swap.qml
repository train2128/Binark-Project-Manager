import QtQuick

// Shows one of several views. On a change the old one fades and the next rises into place.
Item {
    id: s
    property string page            // "view", or "view:detail" to also animate a change of detail
    property var views: ({})
    property string shown
    Component.onCompleted: shown = page
    onPageChanged: if (shown) change.restart()
    Loader {
        id: l
        width: parent.width
        height: parent.height
        sourceComponent: s.views[s.shown.split(":")[0]] ?? null
    }
    SequentialAnimation {
        id: change
        NumberAnimation { target: l; property: "opacity"; to: 0; duration: 80 }
        ScriptAction { script: { s.shown = s.page; l.y = 14 } }
        ParallelAnimation {
            NumberAnimation { target: l; property: "opacity"; to: 1; duration: 200; easing.type: Easing.OutCubic }
            NumberAnimation { target: l; property: "y"; to: 0; duration: Theme.slide; easing.type: Easing.OutCubic }
        }
    }
}
