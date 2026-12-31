import QtQuick
import QtQuick.Layouts

RecordSheet {
    id: s
    kind: "capture"
    noun: "Capture"
    title: "Edit capture"
    canAccept: form.text.trim() !== ""
    onAccepted: save({ text: form.text.trim(), type: form.type.value })
    CaptureForm { id: form; was: s.was; Layout.fillWidth: true }
}
