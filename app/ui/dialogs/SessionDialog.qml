import QtQuick
import QtQuick.Layouts

RecordSheet {
    id: s
    readonly property string typed: form.command.text.trim()
    readonly property string sid: Platform.sessionId(typed) || (typed === (was.sessionId ?? "") ? typed : "")
    kind: "session"
    noun: "Session"
    title: "Edit session"
    canAccept: form.owner.value !== "" && form.label.text.trim() !== "" && sid !== ""
    problem: typed && !sid ? "No session in this command." : ""
    onOpened: form.label.forceActiveFocus()
    onAccepted: save({ project: form.owner.value, label: form.label.text.trim(), sessionId: sid })
    SessionForm { id: form; was: s.was; Layout.fillWidth: true }
}
