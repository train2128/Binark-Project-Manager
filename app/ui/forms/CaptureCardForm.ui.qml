import QtQuick

Card {
    property var type: ({})
    property string text
    property string about
    property bool selected: false
    border.color: selected || lifted ? Theme.accent : Theme.border
    border.width: selected ? 2 : 1
    Pill { x: 13; y: 12; dot: true; text: type.title; tint: type.color }
    Txt {
        x: 13; y: 42
        width: parent.width - 26
        height: parent.height - 74
        text: parent.text
        size: Theme.large
        strong: true
        wrapMode: Text.Wrap
        verticalAlignment: Text.AlignTop
    }
    Txt { x: 13; y: parent.height - height - 11; width: parent.width - 26; text: about; size: Theme.tiny; color: Theme.text3 }
}
