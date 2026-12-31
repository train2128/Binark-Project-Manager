import QtQuick

Image {
    property string name
    property color color: Theme.text2
    property int size: 16
    width: size
    height: size
    sourceSize: Qt.size(size, size)
    source: name ? "image://icon/" + name + "/" + color : ""
}
