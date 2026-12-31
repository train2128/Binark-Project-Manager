import QtQuick
import QtQuick.Layouts

Card {
    property var rec: ({})
    property var type: ({})
    property var priority: ({})
    property string about
    height: col.implicitHeight + 22
    hotColor: type.color
    Rectangle { y: 10; width: 3; height: parent.height - 20; color: type.color }
    ColumnLayout {
        id: col
        x: 14; y: 11
        width: parent.width - 28
        spacing: 5
        RowLayout {
            spacing: 6
            Icon { name: type.key; color: type.color; size: 13 }
            Txt { text: type.title; color: type.color; size: Theme.tiny; strong: true; Layout.fillWidth: true }
            Dot {
                color: priority.color
                HoverHandler { id: overDot }
                Tip { visible: overDot.hovered; text: priority.title + " priority" }
            }
        }
        Txt {
            text: rec?.title ?? ""
            strong: true
            color: rec?.state === "done" ? Theme.text3 : Theme.text
            wrapMode: Text.Wrap
            maximumLineCount: 3
            Layout.fillWidth: true
        }
        Txt { visible: text !== ""; text: about; size: Theme.tiny; color: Theme.text3; Layout.fillWidth: true }
    }
}
