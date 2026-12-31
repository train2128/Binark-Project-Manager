import QtQuick

SessionsPageForm {
    id: page
    // Coming from the search: show the session that was chosen there.
    function jump() {
        const s = Workspace.get(Ui.focusId)
        if (s.kind === "session")
            find.text = s.label
    }
    Component.onCompleted: jump()
    Connections { target: Ui; function onFocusIdChanged() { page.jump() } }
}
