import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property string label
    spacing: 4
    Layout.fillWidth: true
    Layout.preferredWidth: 100
    Txt { text: parent.label; size: Theme.small; strong: true; color: Theme.text2 }
}
