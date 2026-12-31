pragma Singleton
import QtQuick

// Lets any part of the interface ask the main window for something.
QtObject {
    property string page: "board"
    property string projectId: ""
    property string projectTab: "tracker"
    property string focusId: ""       // note or session to show next; "add" to paste a new session
    // The canvas tool, colour and size, the same in every project until Binark closes.
    property string sketchTool: "pen" // pen, highlighter, shapes, write, text, zone, eraser or hand
    property bool sketchSmart: false  // the pen makes shapes clean and writing into text
    property string sketchShape: "free" // what the shapes tool draws, see SketchCanvas.shape
    property string sketchColor: "ink"
    property int sketchSize: 2

    signal toast(string message, var undo)
    signal dialog(string name, var args)

    function go(name) {
        page = name
    }
    function openProject(id, tab, focus) {
        projectId = id
        projectTab = tab ?? "tracker"
        focusId = focus ?? ""
        page = "project"
    }
    function say(message, undo) {
        toast(message, undo ?? null)
    }
    function open(name, args) {
        dialog(name, args ?? {})
    }
    // For actions that return an error message, or "" when they worked.
    function check(error) {
        if (error)
            say(error)
    }
    function removeWithUndo(id, what) {
        Workspace.remove(id)
        say(what + " deleted", () => Workspace.restore(id))
    }
    function deleteProject(id) {
        const name = Workspace.get(id).name
        if (page === "project" && projectId === id)
            go("board")
        const erased = Workspace.eraseProject(id)
        say(name + " deleted", () => Workspace.restoreProject(erased))
    }
    function setStatus(id, status) {
        const was = Workspace.get(id).status
        if (was === status)
            return
        Workspace.update(id, status === "archived" ? { status: status, archivedFrom: was, archivedAt: new Date().toISOString() } : { status: status })
        saidMoved(id, was, status)
    }
    function saidMoved(id, from, to) {
        say(Workspace.get(id).name + " moved to " + Theme.status(to).title, () => Workspace.update(id, { status: from }))
    }
    function addSession(project) {
        if (project) {
            openProject(project, "sessions", "add")
        } else {
            focusId = "add"
            go("sessions")
        }
    }
    function copySession(session) {
        Platform.copy(command(session))
        say(session.device && session.device !== Platform.deviceName
            ? "Command copied. This session was saved on " + session.device + ", so run it there."
            : "Command copied. Paste it in a terminal.")
    }
    // Text to paste to an AI agent, so it finds the project's files. An empty id means all projects.
    function copyPrompt(project) {
        Platform.copy(Mirror.prompt(project))
        say("Prompt copied. Paste it to Claude or another AI agent.")
    }
    // The newest one saved on this computer: a session saved on another one only resumes there.
    function lastSession(project) {
        const all = Workspace.live.list("sessions", { project: project })
        return all.find(s => s.device === Platform.deviceName) ?? all[0] ?? null
    }
    readonly property string osPathField: Platform.windows ? "pathWindows" : "pathLinux"
    function osPath(project) {
        return project[osPathField] ?? ""
    }
    function command(session) {
        return Platform.resumeCommand(osPath(Workspace.live.get(session.project ?? "")), session.sessionId ?? "")
    }
    // Accepts what people paste: a full link, github.com/me/app, or the git@ address.
    function repoLink(text) {
        const t = text.trim().replace(/^git@([^:]+):/, "https://$1/").replace(/\.git$/, "")
        return !t || /^https?:\/\//i.test(t) ? t : "https://" + t
    }
    function repoName(link) {
        return link.replace(/^https?:\/\/(www\.)?/i, "").replace(/^github\.com\//i, "").replace(/\/$/, "")
    }
    function ago(iso) {
        if (!iso)
            return ""
        const then = new Date(iso), s = (Date.now() - then.getTime()) / 1000
        if (s < 60) return "just now"
        if (s < 3600) return Math.floor(s / 60) + " min ago"
        if (s < 86400) return Math.floor(s / 3600) + " h ago"
        if (s < 172800) return "yesterday"
        if (s < 604800) return Math.floor(s / 86400) + " days ago"
        return then.toLocaleDateString(Qt.locale(), "d MMM yyyy")
    }
    function day(iso) {
        if (!iso)
            return ""
        const p = iso.split("-")
        return new Date(p[0], p[1] - 1, p[2]).toLocaleDateString(Qt.locale(), "ddd d MMM")
    }
    function today() {
        return Qt.formatDate(new Date(), "yyyy-MM-dd")
    }
}
