import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: win
    property bool startHidden: false
    width: 1440
    height: 900
    minimumWidth: 1020
    minimumHeight: 640
    visible: false
    title: Platform.name + " — " + pageTitle
    color: Theme.bg
    readonly property string pageTitle: ({ board: "Board", inbox: "Inbox", sessions: "Sessions" })[Ui.page]
                                        ?? Workspace.live.get(Ui.projectId).name ?? ""

    Component.onCompleted: if (!startHidden) showMain()

    function showMain() {
        visible = true
        if (visibility === Window.Minimized)
            showNormal()
        raise()
        requestActivate()
    }
    function showCapture() {
        captureWindow.active = true
        captureWindow.item.present()
    }
    function openDialog(name, args) {
        dialogs.setSource(name + ".qml", args)
    }
    // With the window hidden and no tray icon there would be no way back, so quit after a one-off capture.
    function captureDone() {
        if (!visible && !Platform.closeToTray)
            Qt.quit()
    }

    GridPaper { anchors.fill: parent; minor: Theme.grid; major: Theme.gridMajor }

    TopBar { id: bar; width: parent.width; z: 2 }
    Swap {
        anchors { fill: parent; topMargin: bar.height }
        page: Ui.page === "project" ? "project:" + Ui.projectId : Ui.page
        views: ({ board: board, inbox: inbox, sessions: sessions, project: project })
    }
    Component { id: board; BoardPage {} }
    Component { id: inbox; InboxPage {} }
    Component { id: sessions; SessionsPage {} }
    Component { id: project; ProjectPage { projectId: Ui.projectId } }

    Loader {
        id: dialogs
        onLoaded: {
            const sheet = item // one dialog can open the next
            sheet.closed.connect(() => Qt.callLater(() => { if (dialogs.item === sheet) dialogs.source = "" }))
            item.open()
        }
    }
    Loader {
        id: captureWindow
        active: false
        sourceComponent: CaptureWindow { onDone: win.captureDone() }
    }
    Toast { id: toast }

    Connections {
        target: Ui
        function onToast(message, undo) { toast.show(message, undo) }
        function onDialog(name, args) { win.openDialog(name, args) }
    }
    Connections {
        target: Workspace
        function onFailed(message) { toast.show("Could not save: " + message, null) }
    }
    Connections {
        target: Mirror
        function onImported(text) { toast.show(text, null) }
    }

    readonly property bool keys: dialogs.status !== Loader.Ready
    Shortcut { enabled: win.keys; sequence: "Ctrl+K"; onActivated: bar.focusSearch() }
    Shortcut { enabled: win.keys; sequence: "Ctrl+N"; onActivated: Ui.open("ProjectDialog") }
    Shortcut { enabled: win.keys; sequence: "Ctrl+Alt+N"; onActivated: win.showCapture() }
    Shortcut {
        enabled: win.keys
        sequence: "Ctrl+Shift+S"
        onActivated: Ui.addSession(Ui.page === "project" ? Ui.projectId : "")
    }
    Shortcut { enabled: win.keys; sequence: "Ctrl+1"; onActivated: Ui.go("board") }
    Shortcut { enabled: win.keys; sequence: "Ctrl+2"; onActivated: Ui.go("inbox") }
    Shortcut { enabled: win.keys; sequence: "Ctrl+3"; onActivated: Ui.go("sessions") }
    Shortcut { enabled: win.keys; sequence: "Ctrl+,"; onActivated: Ui.open("SettingsDialog") }
}
