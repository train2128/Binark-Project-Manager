import QtQuick

SessionAddForm {
    id: a
    property string projectId: ""       // empty: ask which project
    readonly property string sid: Platform.sessionId(paste.text)
    readonly property var existing: sid ? Workspace.live.list("sessions", { sessionId: sid })[0] ?? null : null
    signal saved(string id)
    function submit() {
        if (!ready)
            return
        const id = Workspace.add("session", {
            project: projectId || owner.value, label: name.text.trim() || "Session " + sid.slice(0, 8),
            sessionId: sid, device: Platform.deviceName, usedAt: new Date().toISOString()
        })
        paste.clear()
        name.clear()
        paste.forceActiveFocus()
        Ui.say("Session saved")
        saved(id)
    }
    function take() {
        if (Ui.focusId !== "add")
            return
        Ui.focusId = ""
        paste.forceActiveFocus()
    }
    Component.onCompleted: take()
    Connections { target: Ui; function onFocusIdChanged() { Qt.callLater(a.take) } }

    pickProject: projectId === ""
    found: sid !== "" && !existing
    ready: found && (projectId !== "" || owner.value !== "")
    verdict: !sid ? "No session in this text" : existing ? "Already saved: " + existing.label : "Session found"
    verdictColor: !sid ? Theme.danger : existing ? Theme.orange : Theme.ok
    Behavior on implicitHeight { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
    Behavior on border.color { ColorAnimation { duration: Theme.quick } }
    paste.onAccepted: if (sid) name.forceActiveFocus()
    paste.onTextEdited: if (found && paste.text.length > 20) name.forceActiveFocus()
    name.onAccepted: submit()
    save.onClicked: submit()
}
