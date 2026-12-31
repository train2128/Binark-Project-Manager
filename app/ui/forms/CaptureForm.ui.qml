import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property var was: ({})
    property alias type: type
    property alias text: area.text
    spacing: 12
    Labeled { label: "Type"; Select { id: type; model: Theme.captureTypes; value: was.type } }
    Area { id: area; Layout.fillWidth: true; implicitHeight: 120; text: was.text ?? "" }
}
