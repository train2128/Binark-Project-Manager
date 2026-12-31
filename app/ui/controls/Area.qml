import QtQuick
import QtQuick.Controls.Basic

ScrollView {
    id: s
    property alias text: area.text
    property alias placeholderText: area.placeholderText
    property alias area: area
    property bool framed: true
    implicitHeight: 96
    clip: true
    background: Rectangle {
        radius: Theme.radius
        visible: s.framed
        color: Theme.field
        border.color: area.activeFocus ? Theme.accent : Theme.border
        border.width: area.activeFocus ? 2 : 1
    }
    TextArea {
        id: area
        wrapMode: TextArea.Wrap
        color: Theme.text
        placeholderTextColor: Theme.text3
        selectionColor: Theme.accent
        selectedTextColor: Theme.accentText
        selectByMouse: true
        font.family: Theme.font
        font.pixelSize: Theme.normal
        leftPadding: 12; rightPadding: 12; topPadding: 9; bottomPadding: 9
        background: null
        KeyNavigation.priority: KeyNavigation.BeforeItem
        KeyNavigation.tab: s.nextItemInFocusChain()
    }
}
