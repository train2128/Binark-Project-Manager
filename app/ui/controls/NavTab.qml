import QtQuick

// A page button in the top bar.
Btn {
    id: tab
    property string page
    property int badge: 0
    readonly property bool current: Ui.page === page || (page === "board" && Ui.page === "project")
    implicitHeight: 36
    implicitWidth: label.implicitWidth + 26
    onClicked: Ui.go(page)
    background: Rectangle {
        radius: Theme.radius
        color: Theme.hover
        opacity: !tab.current && (tab.hovered || tab.visualFocus) ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Theme.quick } }
    }
    contentItem: Item {
        Row {
            id: label
            anchors.centerIn: parent
            spacing: 8
            Icon { name: tab.glyph; color: tab.current ? Theme.accent : Theme.text2; anchors.verticalCenter: parent.verticalCenter }
            Txt { text: tab.text; size: Theme.large; strong: true; color: tab.current ? Theme.text : Theme.text2; anchors.verticalCenter: parent.verticalCenter }
            Rectangle {
                visible: tab.badge > 0
                width: Math.max(19, n.implicitWidth + 10); height: 19; radius: 10
                color: Theme.orange
                anchors.verticalCenter: parent.verticalCenter
                Txt { id: n; anchors.centerIn: parent; text: tab.badge; color: Theme.accentText; size: Theme.tiny; bold: true }
            }
        }
    }
}
