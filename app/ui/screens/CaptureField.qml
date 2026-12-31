import QtQuick

CaptureFieldForm {
    id: c
    property string help: "Start with  bug:  idea:  or  @project  to sort it as you type"
    readonly property var preview: Workspace.live.previewCapture(field.text)
    signal captured()
    hint: field.text.trim() ? "Enter → " + (preview.projectName || "Inbox") + " · " + Theme.type(preview.type).title : help
    field.onAccepted: {
        const r = Workspace.capture(field.text)
        if (!r.id)
            return
        field.clear()
        Ui.say((r.projectName ? "Added to " + r.projectName : "Saved to Inbox") + " · " + Theme.type(r.type).title,
               () => Workspace.remove(r.id))
        captured()
    }
}
