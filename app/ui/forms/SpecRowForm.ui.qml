import QtQuick

// One line of the spec sheet. With an icon, the line is a button.
Rectangle {
    property string label
    property string value
    property string empty
    property string glyph
    property string tip
    property color tint: Theme.text
    property bool mono: false
    property alias tap: tap
    width: parent.width
    height: 44
    color: "transparent"
    Rectangle { anchors.fill: parent; color: Theme.accent; opacity: over.hovered ? 0.07 : 0 }
    Line {}
    Rectangle { x: 124; width: 1; height: parent.height; color: Theme.border }
    Txt { x: 13; anchors.verticalCenter: parent.verticalCenter; text: label; mono: true; size: Theme.label; bold: true; color: Theme.text3 }
    Txt {
        x: 136
        width: parent.width - x - 40
        anchors.verticalCenter: parent.verticalCenter
        text: value || empty
        mono: parent.mono && value !== ""
        size: mono ? Theme.small : Theme.normal
        strong: value !== "" && !parent.mono
        color: value ? tint : Theme.text3
        elide: parent.mono ? Text.ElideMiddle : Text.ElideRight
    }
    Icon { anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter } name: glyph; visible: glyph !== ""; size: 15; color: over.hovered ? Theme.accent : Theme.text3 }
    Hover { id: over }
    TapHandler { id: tap }
    Tip { visible: over.hovered && tip !== ""; text: tip }
}
