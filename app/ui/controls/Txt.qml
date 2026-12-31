import QtQuick

// All plain text. `size` is one of the sizes in Theme.
Text {
    property int size: Theme.normal
    property bool mono: false
    property bool bold: false
    property bool strong: false     // between normal and bold
    property bool center: false
    color: Theme.text
    font.family: mono ? Theme.mono : Theme.font
    font.pixelSize: size
    font.weight: bold ? Font.Bold : strong ? Font.DemiBold : Font.Normal
    horizontalAlignment: center ? Text.AlignHCenter : Text.AlignLeft
    elide: Text.ElideRight
    textFormat: Text.PlainText
    verticalAlignment: Text.AlignVCenter
}
