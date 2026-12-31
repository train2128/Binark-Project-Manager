import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property bool empty: false
    property alias add: add
    property alias list: list
    spacing: 12
    Btn { id: add; text: "Log a meeting"; glyph: "plus" }
    Txt { visible: empty; text: "No meetings logged yet."; color: Theme.text3 }
    List { id: list; Layout.fillWidth: true; Layout.fillHeight: true }
}
