import QtQuick
import QtQuick.Layouts

RecordSheet {
    id: s
    property string project
    property string itemState: "todo"
    kind: "item"
    noun: Theme.type(was.type).title
    blank: ({ project: project, type: "task", state: itemState, priority: "normal" })
    title: recordId ? "Edit " + noun.toLowerCase() : "New task, bug or request"
    acceptText: recordId ? "Save" : "Add"
    canAccept: form.title.text.trim() !== "" && form.owner.value !== ""
    onOpened: form.title.forceActiveFocus()
    onAccepted: save({ project: form.owner.value, type: form.type.value, title: form.title.text.trim(), details: form.details.text.trim(),
                       state: form.work.value, priority: form.priority.value, release: form.release.text.trim() })
    ItemForm { id: form; was: s.was; Layout.fillWidth: true }
}
