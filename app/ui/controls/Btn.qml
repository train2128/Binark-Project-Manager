import QtQuick
import QtQuick.Templates as T

T.Button {
    id: b
    property string glyph
    property string look: "plain" // plain, primary, soft, dark, danger, ok, ghost
    property int textSize: Theme.normal
    property color fg: look === "primary" || look === "danger" || look === "ok" ? Theme.accentText
                              : look === "dark" ? Theme.textInverse
                              : look === "soft" ? Theme.accent : Theme.text
    readonly property color base: look === "primary" ? Theme.accent : look === "danger" ? Theme.danger : look === "ok" ? Theme.ok
                                : look === "dark" ? Theme.text
                                : look === "soft" ? Qt.alpha(Theme.accent, 0.12)
                                : look === "ghost" ? "transparent" : Theme.card
    implicitHeight: Theme.touch ? 44 : 34
    implicitWidth: row.implicitWidth + 26
    hoverEnabled: true
    opacity: enabled ? 1 : 0.5
    Accessible.name: text
    scale: down ? 0.965 : 1
    Behavior on scale { NumberAnimation { duration: 90; easing.type: Easing.OutCubic } }
    background: Rectangle {
        radius: Math.min(8, height / 2)
        color: b.look === "plain" || b.look === "ghost"
               ? (b.hovered ? Theme.hover : b.base)
               : b.look === "soft" ? Qt.alpha(Theme.accent, b.hovered ? 0.24 : 0.12)
               : b.hovered ? Qt.lighter(b.base, 1.12) : b.base
        border.width: b.visualFocus ? 2 : b.look === "plain" ? 1 : 0
        border.color: b.visualFocus ? Theme.orange : b.hovered ? Theme.accent : Theme.borderStrong
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        Behavior on border.color { ColorAnimation { duration: Theme.quick } }
    }
    contentItem: Item {
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 7
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: b.glyph !== ""
                name: b.glyph
                color: b.fg
                size: b.textSize + 2
            }
            Txt {
                anchors.verticalCenter: parent.verticalCenter
                visible: text !== ""
                text: b.text
                color: b.fg
                font.pixelSize: b.textSize
                font.weight: Font.DemiBold
                width: Math.min(implicitWidth, Math.max(20, b.width - 8 - (b.glyph ? b.textSize + 9 : 0)))
            }
        }
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
