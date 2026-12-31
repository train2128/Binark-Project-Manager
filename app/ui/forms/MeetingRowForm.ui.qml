import QtQuick
import QtQuick.Layouts

Item {
    property string day
    property string summary
    property string notes
    property bool upcoming: false
    property bool latest: false
    property alias tap: tap
    height: box.height + 12
    Rectangle { x: 8; width: 2; height: parent.height; color: Theme.borderStrong }
    Dot { x: 3; y: 16; size: 12; color: upcoming ? Theme.accent : latest ? Theme.orange : Theme.card; border.color: Theme.borderStrong; border.width: 2 }
    Card {
        id: box
        x: 30
        width: Math.min(parent.width - 34, 760)
        height: col.implicitHeight + 24
        ColumnLayout {
            id: col
            x: 16; y: 12
            width: parent.width - 32
            spacing: 4
            RowLayout {
                Txt { text: day; bold: true }
                Pill { visible: upcoming; text: "upcoming" }
            }
            Txt { text: summary; Layout.fillWidth: true; wrapMode: Text.Wrap; strong: true; color: Theme.text2 }
            Txt { visible: text !== ""; text: notes; Layout.fillWidth: true; wrapMode: Text.Wrap; color: Theme.text2 }
        }
        Hover {}
        TapHandler { id: tap }
    }
}
