import QtQuick
import QtQuick.Layouts

Item {
    property string view: "board"
    property int archivedCount: 0
    property bool archiveHot: false    // a card is held over the Archive button
    property bool empty: false
    property alias segments: segments
    property alias archive: archive
    property alias swap: swap
    property alias firstProject: firstProject
    RowLayout {
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 30; topMargin: 14 }
        height: 62
        spacing: 20
        RowLayout {
            spacing: 16
            Layout.alignment: Qt.AlignTop
            Txt { text: "Projects"; size: Theme.title; bold: true }
            Segments {
                id: segments
                value: view
                options: [{ key: "board", title: "Board", glyph: "board" }, { key: "map", title: "Links map", glyph: "link" }]
            }
        }
        Item { Layout.fillWidth: true }
        CaptureField { Layout.preferredWidth: 400; Layout.alignment: Qt.AlignTop }
        Btn {
            id: archive
            objectName: "archive"
            Layout.alignment: Qt.AlignTop
            implicitHeight: 40
            glyph: "archived"
            text: archivedCount ? "Archive  " + archivedCount : "Archive"
            look: archiveHot ? "dark" : "plain"
            scale: archiveHot ? 1.08 : down ? 0.965 : 1
        }
    }
    Swap {
        id: swap
        page: view
        anchors { fill: parent; leftMargin: 30; rightMargin: 30; topMargin: 80; bottomMargin: 18 }
    }
    Card {
        visible: empty
        anchors.centerIn: parent
        width: 380
        height: start.implicitHeight + 48
        radius: Theme.panelRadius
        lifted: true
        ColumnLayout {
            id: start
            anchors.centerIn: parent
            width: parent.width - 48
            spacing: 12
            Txt { text: "Start with your first project"; size: Theme.heading; bold: true; Layout.alignment: Qt.AlignHCenter }
            Txt { text: "Add its folder, then track its work, notes and Claude sessions here."; color: Theme.text2; wrapMode: Text.Wrap; center: true; Layout.fillWidth: true }
            Btn { id: firstProject; text: "New project"; glyph: "plus"; look: "primary"; Layout.alignment: Qt.AlignHCenter }
        }
    }
}
