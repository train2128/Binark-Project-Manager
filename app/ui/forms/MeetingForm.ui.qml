import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property var was: ({})
    property alias summary: summary
    property alias date: date
    property alias notes: notes
    spacing: 12
    RowLayout {
        spacing: 12
        Labeled { label: "Summary"; Layout.preferredWidth: 220; Field { id: summary; Layout.fillWidth: true; text: was.summary ?? ""; placeholderText: "2 bugs, 1 request, demo went well" } }
        Labeled { label: "Date"; DateField { id: date; Layout.fillWidth: true; value: was.date } }
    }
    Labeled { label: "Notes"; Area { id: notes; Layout.fillWidth: true; implicitHeight: 140; text: was.notes ?? "" } }
}
