import QtQuick
import QtQuick.Layouts

RecordSheet {
    id: s
    property string status: "active"
    kind: "project"
    blank: ({ status: status })
    title: recordId ? "Edit project" : "New project"
    acceptText: recordId ? "Save" : "Create project"
    canAccept: form.name.text.trim() !== ""
    onOpened: form.name.forceActiveFocus()
    function remove() { Ui.open("DeleteProjectDialog", { recordId: recordId }) } // asks first
    onAccepted: {
        const status = form.status.value
        const data = {
            name: form.name.text.trim(), summary: form.summary.text.trim(),
            currentVersion: form.version.text.trim(), nextVersion: form.next.text.trim(), repo: Ui.repoLink(form.repo.text),
            showMeetings: form.meetings.checked,
            [Ui.osPathField]: form.folder.text.trim() // the other system's folder stays as it is
        }
        save(recordId ? data : Object.assign(data, { status: status }))
        if (recordId)
            Ui.setStatus(recordId, status)
    }
    ProjectForm {
        id: form
        Layout.fillWidth: true
        was: s.was
        system: Platform.windows ? "Windows" : "Linux"
        otherSystem: Platform.windows ? "Linux" : "Windows"
        savedFolder: Ui.osPath(s.was)
        hasMeetings: s.was.showMeetings ?? (!!s.recordId && Workspace.count("meetings", { project: s.recordId }) > 0)
        browse.onClicked: picker.pick(folder.text)
    }
    FolderPicker { id: picker; onPicked: path => form.folder.text = path }
}
