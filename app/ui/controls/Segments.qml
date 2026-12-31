import QtQuick

Rectangle {
    id: s
    property var options: []
    property string value
    signal picked(string key)
    implicitWidth: row.implicitWidth + 6
    implicitHeight: Theme.touch ? 44 : 34
    radius: Theme.radius + 1
    color: Theme.card
    border.color: Theme.border
    Glide { items: picks; index: s.options.findIndex(o => o.key === s.value); x0: 3; y: 3; height: s.height - 6; radius: 7; color: Theme.selected }
    Row {
        id: row
        x: 3; y: 3
        Repeater {
            id: picks
            model: s.options
            Btn {
                id: b
                required property var modelData
                implicitHeight: s.implicitHeight - 6
                textSize: Theme.small
                glyph: modelData.glyph ?? ""
                text: modelData.title
                look: "ghost"
                background: Rectangle { radius: 7; color: Theme.hover; opacity: s.value !== b.modelData.key && (b.hovered || b.visualFocus) ? 1 : 0; Behavior on opacity { NumberAnimation { duration: Theme.quick } } }
                onClicked: s.picked(modelData.key)
            }
        }
    }
}
