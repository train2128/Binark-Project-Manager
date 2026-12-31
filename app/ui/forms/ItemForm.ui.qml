import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property var was: ({})
    property alias title: title
    property alias type: type
    property alias priority: priority
    property alias owner: owner
    property alias work: work
    property alias release: release
    property alias details: details
    spacing: 12
    Labeled { label: "Title"; Field { id: title; objectName: "itemTitle"; Layout.fillWidth: true; text: was.title ?? "" } }
    RowLayout {
        spacing: 12
        Labeled { label: "Type"; Select { id: type; Layout.fillWidth: true; model: Theme.types; value: was.type } }
        Labeled { label: "Priority"; Select { id: priority; Layout.fillWidth: true; model: Theme.priorities; value: was.priority ?? "normal" } }
    }
    RowLayout {
        spacing: 12
        Labeled { label: "Project"; ProjectSelect { id: owner; Layout.fillWidth: true; value: was.project ?? "" } }
        Labeled { label: "State"; Select { id: work; Layout.fillWidth: true; model: Theme.states; value: was.state } }
        Labeled { label: "Release"; Field { id: release; Layout.fillWidth: true; text: was.release ?? ""; placeholderText: "optional" } }
    }
    Labeled { label: "Details"; Area { id: details; Layout.fillWidth: true; implicitHeight: 110; text: was.details ?? "" } }
}
