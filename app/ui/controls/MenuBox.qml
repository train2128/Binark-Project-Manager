import QtQuick
import QtQuick.Controls.Basic

Menu {
    padding: 5
    width: 210
    background: Card { implicitWidth: 210 }
    delegate: Entry {}
    component Entry: MenuItem {
        id: e
        property string glyph
        property color tint: Theme.text
        implicitHeight: 32
        implicitWidth: 200
        background: Rectangle { radius: 6; color: e.highlighted ? Theme.selected : "transparent" }
        contentItem: Row {
            spacing: 9
            leftPadding: 4
            Icon { name: e.glyph; color: e.tint; size: 14; anchors.verticalCenter: parent.verticalCenter }
            Txt { text: e.text; color: e.tint; anchors.verticalCenter: parent.verticalCenter }
        }
    }
}
