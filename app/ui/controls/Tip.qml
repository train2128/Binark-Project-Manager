import QtQuick
import QtQuick.Controls.Basic

ToolTip {
    id: tip
    delay: 500
    contentItem: Txt { text: tip.text; color: Theme.textInverse; size: Theme.small }
    background: Rectangle { radius: 6; color: Theme.text }
}
