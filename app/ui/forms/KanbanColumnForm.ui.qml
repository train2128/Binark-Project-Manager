import QtQuick
import QtQuick.Layouts

Rectangle {
    property var info: ({})         // {key, title, color?}
    property color tint: info.color ?? Theme.accent
    property bool icons: false
    property int count: 0
    property string addText
    property bool target: false     // a card is held over this column
    property bool atEnd: false      // and would land at its end
    property real slotY: 0
    property real slotHeight: 0
    property alias list: list
    property alias add: add
    radius: Theme.panelRadius
    color: Theme.column
    border.color: target ? tint : "transparent"
    border.width: 2
    RowLayout {
        x: 14; y: 10
        width: parent.width - 24
        height: 32
        spacing: 9
        Rectangle {
            visible: icons
            width: 28; height: 28; radius: Theme.radius
            color: "transparent"
            Rectangle { anchors.fill: parent; radius: Theme.radius; color: tint; opacity: 0.18 }
            Icon { anchors.centerIn: parent; name: icons ? info.key : ""; color: tint }
        }
        Txt { text: info.title; size: Theme.large; strong: true; Layout.fillWidth: true; Layout.maximumWidth: implicitWidth + 1 }
        Txt { text: count; color: Theme.text3 }
        Item { Layout.fillWidth: true; Layout.preferredWidth: 0 }
        IconBtn { id: add; glyph: "plus"; tip: "Add to " + info.title }
    }
    List {
        id: list
        anchors { fill: parent; leftMargin: 12; rightMargin: 12; topMargin: 50; bottomMargin: 8 }
        cacheBuffer: 100000
        acceptedButtons: Qt.NoButton // mouse drags move cards; the wheel and touch scroll
    }
    Rectangle { // where the card will land
        visible: target
        x: 12
        y: slotY || y
        width: parent.width - 24
        height: Math.min(slotHeight, parent.height - y - 8)
        radius: Theme.cardRadius
        color: "transparent"
        border.color: tint
        opacity: 0.6
        Rectangle { anchors.fill: parent; radius: parent.radius; color: tint; opacity: 0.13 }
    }
}
