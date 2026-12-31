import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property bool empty: false
    property alias close: close
    property alias list: list
    spacing: 12
    RowLayout {
        spacing: 10
        Icon { name: "archived"; size: 20 }
        Txt { text: "Archive"; size: Theme.heading; bold: true; Layout.fillWidth: true }
        IconBtn { id: close; glyph: "x"; tip: "Close" }
    }
    Txt { text: empty ? "Nothing here yet. Drop a project on Archive when it is done." : "Finished projects, with everything in them."; color: Theme.text2; wrapMode: Text.Wrap; Layout.fillWidth: true }
    List { id: list; Layout.fillWidth: true; Layout.fillHeight: true; spacing: 12 }
}
