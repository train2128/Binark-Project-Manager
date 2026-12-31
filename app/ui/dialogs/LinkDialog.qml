import QtQuick
import QtQuick.Layouts

RecordSheet {
    id: s
    property string from
    property string to
    readonly property string a: form.from.value
    readonly property string b: form.to.value
    kind: "link"
    noun: "Link"
    blank: ({ a: from, b: to, twoWay: true })
    title: recordId ? "Edit link" : "Link two projects"
    removeText: recordId ? "Remove link" : ""
    canAccept: a !== "" && b !== "" && a !== b && problem === ""
    problem: !recordId && a && b && Workspace.linksOf(a).some(l => l.id === b) ? "These projects are already linked." : ""
    onAccepted: save({ a: a, b: b, note: form.note.text.trim(), twoWay: form.twoWay.checked })
    LinkForm { id: form; was: s.was; Layout.fillWidth: true }
}
