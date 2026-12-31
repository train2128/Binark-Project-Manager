import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property string name
    property string contents
    spacing: 10
    Txt { text: name; size: Theme.large; bold: true; wrapMode: Text.Wrap; Layout.fillWidth: true }
    Txt { visible: contents !== ""; text: contents; color: Theme.danger; wrapMode: Text.Wrap; Layout.fillWidth: true }
    Txt {
        text: "The project and everything in it is deleted, also from the AI folder. To keep it out of the way instead, archive it."
        color: Theme.text2; wrapMode: Text.Wrap; Layout.fillWidth: true
    }
    Txt { text: "The folder with your code is not touched."; color: Theme.text2; wrapMode: Text.Wrap; Layout.fillWidth: true }
}
