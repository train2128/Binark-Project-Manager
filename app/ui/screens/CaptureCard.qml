import QtQuick

CaptureCardForm {
    property var rec: ({})
    type: Theme.type(rec.type)
    text: rec.text ?? ""
    about: [rec.device, Ui.ago(rec.createdAt)].filter(x => x).join(" · ")
}
