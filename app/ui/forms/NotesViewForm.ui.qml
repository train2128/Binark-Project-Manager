import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

RowLayout {
    property bool open: false       // a note is chosen
    property bool preview: false
    property alias add: add
    property alias list: list
    property alias title: title
    property alias mode: mode
    property alias remove: remove
    property alias body: body
    property alias reader: reader
    spacing: 16
    ColumnLayout {
        Layout.preferredWidth: 220
        Layout.maximumWidth: 220
        Layout.fillHeight: true
        spacing: 8
        Btn { id: add; text: "New note"; glyph: "plus"; Layout.fillWidth: true }
        List { id: list; Layout.fillWidth: true; Layout.fillHeight: true; spacing: 4 }
    }
    Card {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: 12
        Txt { visible: !open; anchors.centerIn: parent; text: "No notes yet. They support Markdown."; color: Theme.text3 }
        ColumnLayout {
            visible: open
            anchors { fill: parent; margins: 14 }
            spacing: 8
            RowLayout {
                TextField {
                    id: title
                    Layout.fillWidth: true
                    font.pixelSize: Theme.heading
                    font.weight: Font.Bold
                    color: Theme.text
                    selectionColor: Theme.accent
                    placeholderText: "Title"
                    placeholderTextColor: Theme.text3
                    background: null
                    leftPadding: 6
                }
                Segments { id: mode; value: preview ? "read" : "write"; options: [{ key: "write", title: "Write" }, { key: "read", title: "Read" }] }
                IconBtn { id: remove; glyph: "trash"; tip: "Delete note" }
            }
            Line { Layout.fillWidth: true }
            Area {
                id: body
                visible: !preview
                framed: false
                Layout.fillWidth: true
                Layout.fillHeight: true
                placeholderText: "Write in Markdown: # heading, - list, **bold**, `code`…"
                area.font.pixelSize: Theme.large
            }
            ScrollView {
                id: scroll
                visible: preview
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth
                Text {
                    id: reader
                    width: scroll.availableWidth
                    padding: 10
                    text: preview ? body.text : ""
                    textFormat: Text.MarkdownText
                    wrapMode: Text.Wrap
                    color: Theme.text
                    linkColor: Theme.accent
                    font.family: Theme.font
                    font.pixelSize: Theme.large
                    lineHeight: 1.15
                    HoverHandler { cursorShape: reader.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor }
                }
            }
        }
    }
}
