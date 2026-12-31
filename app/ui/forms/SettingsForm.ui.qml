import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property bool windows: false
    property string hotkeyHelp
    property string dataFolder
    property string mirrorText
    property bool mirrorFailed: false
    property string version
    property alias device: device
    property alias look: look
    property alias shell: shell
    property alias tray: tray
    property alias tablet: tablet
    property alias mirror: mirror
    property alias mirrorFolder: mirrorFolder
    property alias openMirror: openMirror
    property alias pickMirror: pickMirror
    property alias copyPrompt: copyPrompt
    property alias openData: openData
    spacing: 12
    RowLayout {
        spacing: 12
        Labeled { label: "Name of this computer"; Field { id: device; Layout.fillWidth: true } }
        Labeled { label: "Theme"; Segments { id: look; options: [{ key: "paper", title: "Paper", glyph: "sun" }, { key: "night", title: "Night", glyph: "moon" }] } }
    }
    RowLayout {
        visible: windows
        Txt { text: "Session commands are for"; Layout.fillWidth: true }
        Segments { id: shell; options: [{ key: "cmd", title: "Command Prompt" }, { key: "powershell", title: "PowerShell" }] }
    }
    Labeled {
        label: "Tablet mode"
        RowLayout {
            spacing: 12
            Segments { id: tablet; objectName: "tabletMode" }
            Txt {
                text: windows ? "Bigger buttons and fields for fingers. Auto turns it on with Windows tablet mode, when the keyboard comes off."
                              : "Bigger buttons and fields for fingers."
                color: Theme.text2
                size: Theme.small
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }
    }
    Check { id: tray; text: "Keep running in the tray when the window is closed" }
    Txt { text: "Quick capture: " + hotkeyHelp; color: Theme.text2; size: Theme.small; wrapMode: Text.Wrap; Layout.fillWidth: true }
    Line { Layout.fillWidth: true }
    Toggle { id: mirror; objectName: "mirrorSwitch"; text: "Keep a folder that Claude and other AI agents can read and edit" }
    RowLayout {
        visible: mirror.checked
        spacing: 8
        Field { id: mirrorFolder; readOnly: true; mono: true; Layout.fillWidth: true }
        Btn { id: pickMirror; text: "Change…"; implicitHeight: 36 }
        Btn { id: openMirror; text: "Open"; implicitHeight: 36 }
        Btn { id: copyPrompt; objectName: "copyPrompt"; text: "Copy prompt"; glyph: "copy"; implicitHeight: 36 }
    }
    Txt { visible: mirror.checked && text !== ""; text: mirrorText; color: mirrorFailed ? Theme.danger : Theme.text3; size: Theme.small; wrapMode: Text.Wrap; Layout.fillWidth: true }
    Line { Layout.fillWidth: true }
    RowLayout {
        spacing: 8
        Icon { name: "folder"; color: Theme.accent }
        Txt { text: "Everything stays on this computer, in " + dataFolder; color: Theme.text2; size: Theme.small; wrapMode: Text.Wrap; Layout.fillWidth: true }
        Btn { id: openData; text: "Open"; implicitHeight: 30 }
    }
    Txt { text: "Binark " + version; color: Theme.text3; size: Theme.tiny }
}
