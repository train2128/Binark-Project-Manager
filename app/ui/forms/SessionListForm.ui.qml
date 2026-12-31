import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property string projectId
    property string emptyText
    property alias add: add
    property alias groups: groups
    spacing: 14
    SessionAdd { id: add; projectId: parent.projectId; Layout.fillWidth: true }
    Txt { visible: text !== ""; text: emptyText; color: Theme.text3; Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 60 }
    Scroller {
        id: scroll
        Layout.fillWidth: true
        Layout.fillHeight: true
        Column {
            width: scroll.width
            spacing: 14
            Repeater { id: groups }
        }
    }
}
