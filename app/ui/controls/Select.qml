import QtQuick
import QtQuick.Controls.Basic

// Choices are [{key, title, color?}]; `value` is the chosen key.
ComboBox {
    id: c
    property string value
    signal chosen(string key)
    implicitHeight: 36
    implicitWidth: 180
    textRole: "title"
    valueRole: "key"
    font.pixelSize: Theme.normal
    function refresh() {
        currentIndex = indexOfValue(value)
    }
    onValueChanged: refresh()
    onModelChanged: refresh()
    Component.onCompleted: refresh()
    onActivated: i => { value = valueAt(i); chosen(value) }
    background: Rectangle {
        radius: Theme.radius
        color: Theme.field
        border.color: c.visualFocus || c.popup.visible ? Theme.accent : Theme.border
        border.width: c.visualFocus || c.popup.visible ? 2 : 1
    }
    contentItem: Txt {
        leftPadding: 12
        text: c.currentIndex < 0 ? "Choose…" : c.displayText
        color: c.currentIndex < 0 ? Theme.text3 : Theme.text
    }
    indicator: Icon {
        name: "down"; size: 14
        x: c.width - 24
        anchors.verticalCenter: parent.verticalCenter
    }
    delegate: ItemDelegate {
        id: row
        required property var modelData
        required property int index
        width: ListView.view.width
        height: 32
        highlighted: c.highlightedIndex === index
        background: Rectangle { radius: 6; color: row.highlighted ? Theme.selected : "transparent" }
        contentItem: Txt { text: row.modelData.title; font.weight: c.currentIndex === row.index ? Font.DemiBold : Font.Normal }
    }
    popup: Popup {
        y: c.height + 4
        width: c.width
        height: Math.min(contentItem.implicitHeight + 10, 260)
        padding: 5
        background: Card {}
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: c.popup.visible ? c.delegateModel : null
            currentIndex: c.highlightedIndex
            ScrollBar.vertical: Scroll {}
        }
    }
}
