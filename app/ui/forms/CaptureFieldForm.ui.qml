import QtQuick

// One line for a quick thought. It shows where the text will go as you type.
Column {
    property string hint
    property alias field: field
    spacing: 5
    Field { id: field; objectName: "capture"; width: parent.width; height: 40; glyph: "bolt"; placeholderText: "Capture an idea, request or bug…" }
    Txt { width: parent.width; horizontalAlignment: Text.AlignRight; size: Theme.tiny; color: field.text ? Theme.accent : Theme.text3; text: hint }
}
