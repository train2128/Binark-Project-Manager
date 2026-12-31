import QtQuick

// A row of buttons with a highlight that slides to the chosen one. Options are [{key, title}].
Item {
    id: t
    property var options: []
    property string value
    signal picked(string key)
    implicitHeight: Theme.touch ? 44 : 34
    implicitWidth: row.implicitWidth
    Repeater { // the plain buttons, under the highlight
        model: t.options
        Rectangle {
            required property int index
            readonly property Item over: mark.tick >= 0 ? picks.itemAt(index) : null
            x: over?.x ?? 0
            width: over?.width ?? 0
            height: t.height
            radius: Theme.radius
            color: over?.hovered ? Theme.hover : Theme.card
            border.color: Theme.borderStrong
            Behavior on color { ColorAnimation { duration: Theme.quick } }
        }
    }
    Glide { id: mark; items: picks; index: t.options.findIndex(o => o.key === t.value); height: t.height; radius: Theme.radius; color: Theme.text }
    Row {
        id: row
        spacing: 8
        Repeater {
            id: picks
            model: t.options
            Btn {
                id: pick
                required property var modelData
                text: modelData.title
                look: "ghost"
                fg: t.value === modelData.key ? Theme.textInverse : Theme.text
                background: Rectangle { radius: Theme.radius; color: "transparent"; border.color: Theme.orange; border.width: pick.visualFocus ? 2 : 0 }
                onClicked: t.picked(modelData.key)
            }
        }
    }
}
