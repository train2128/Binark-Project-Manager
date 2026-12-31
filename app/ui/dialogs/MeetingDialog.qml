import QtQuick
import QtQuick.Layouts

RecordSheet {
    id: s
    property string project
    kind: "meeting"
    noun: "Meeting"
    blank: ({ project: project, date: Ui.today() })
    title: recordId ? "Edit meeting" : "Log a meeting"
    canAccept: form.summary.text.trim() !== "" && form.date.value !== ""
    onOpened: form.summary.forceActiveFocus()
    onAccepted: save({ project: was.project, date: form.date.value, summary: form.summary.text.trim(), notes: form.notes.text.trim() })
    MeetingForm { id: form; was: s.was; Layout.fillWidth: true }
}
