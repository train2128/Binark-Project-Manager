import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property var was: ({})
    property alias from: from
    property alias to: to
    property alias note: note
    property alias twoWay: twoWay
    spacing: 12
    RowLayout {
        spacing: 12
        Labeled { label: "From"; ProjectSelect { id: from; Layout.fillWidth: true; value: was.a ?? "" } }
        Labeled { label: "To"; ProjectSelect { id: to; Layout.fillWidth: true; except: from.value; value: was.b ?? "" } }
    }
    Labeled { label: "How they connect"; Area { id: note; Layout.fillWidth: true; implicitHeight: 76; text: was.note ?? ""; placeholderText: "Finished ticket → opens a pending sale" } }
    Check { id: twoWay; text: "Works in both directions"; checked: was.twoWay ?? true }
}
