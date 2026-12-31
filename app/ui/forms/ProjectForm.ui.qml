import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property var was: ({})
    property string system          // this computer's: Windows or Linux
    property string otherSystem
    property string savedFolder
    property bool hasMeetings: false
    property alias name: name
    property alias status: status
    property alias summary: summary
    property alias version: version
    property alias next: next
    property alias repo: repo
    property alias folder: folder
    property alias browse: browse
    property alias meetings: meetings
    spacing: 12
    RowLayout {
        spacing: 12
        Labeled { label: "Name"; Layout.preferredWidth: 200; Field { id: name; objectName: "projectName"; Layout.fillWidth: true; text: was.name ?? "" } }
        Labeled { label: "Status"; Select { id: status; Layout.fillWidth: true; model: Theme.statuses; value: was.status } }
    }
    Labeled { label: "Short description"; Field { id: summary; Layout.fillWidth: true; text: was.summary ?? "" } }
    RowLayout {
        spacing: 12
        Labeled { label: "Current version"; Field { id: version; objectName: "projectVersion"; Layout.fillWidth: true; text: was.currentVersion ?? ""; placeholderText: "not released yet" } }
        Labeled { label: "Next version"; Field { id: next; Layout.fillWidth: true; text: was.nextVersion ?? ""; placeholderText: "v0.1" } }
    }
    Labeled { label: "GitHub link"; Field { id: repo; objectName: "projectRepo"; Layout.fillWidth: true; text: was.repo ?? ""; placeholderText: "https://github.com/…" } }
    Labeled {
        label: "Folder on this computer (" + system + ")"
        RowLayout {
            spacing: 10
            Field { id: folder; objectName: "projectFolder"; mono: text !== ""; Layout.fillWidth: true; text: savedFolder; placeholderText: "Pick a folder or type its path" }
            Btn { id: browse; text: "Browse…"; glyph: "folder"; implicitHeight: 36 }
        }
        Txt { text: "The folder on your " + otherSystem + " computer is kept separately; set it there."; color: Theme.text3; size: Theme.small }
    }
    Toggle { id: meetings; objectName: "projectMeetings"; text: "Client project (adds the Meetings tab)"; checked: hasMeetings }
}
