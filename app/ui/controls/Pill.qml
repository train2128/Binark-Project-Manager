import QtQuick

Rectangle {
    id: p
    property string text
    property color tint: Theme.accent
    property string glyph
    property bool dot: false
    implicitWidth: row.implicitWidth + 16
    implicitHeight: 22
    radius: 11
    color: Qt.alpha(tint, Theme.dark ? 0.22 : 0.12)
    Row {
        id: row
        anchors.centerIn: parent
        spacing: 5
        Rectangle { visible: p.dot; width: 6; height: 6; radius: 3; color: p.tint; anchors.verticalCenter: parent.verticalCenter }
        Icon { visible: p.glyph !== ""; name: p.glyph; color: p.tint; size: 12; anchors.verticalCenter: parent.verticalCenter }
        Txt { text: p.text; color: p.tint; size: Theme.tiny; strong: true }
    }
}
