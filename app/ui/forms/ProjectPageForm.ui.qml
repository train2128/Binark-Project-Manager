import QtQuick
import QtQuick.Layouts

Item {
    property var project: ({})
    property var status: ({})
    property var session: null
    property string folder
    property string repoName
    property string sessionText
    property var tabs: []
    property string tab
    property alias back: back
    property alias statusPill: statusPill
    property alias statusTap: statusTap
    property alias edit: edit
    property alias currentRow: currentRow
    property alias nextRow: nextRow
    property alias repoRow: repoRow
    property alias folderRow: folderRow
    property alias openFolder: openFolder
    property alias setUp: setUp
    property alias tabBar: tabBar
    property alias swap: swap
    Column {
        id: title
        x: 30; y: 14
        RowLayout {
            spacing: 4
            Btn { id: back; text: "Board"; look: "ghost"; textSize: Theme.small; implicitHeight: 22; implicitWidth: 46 }
            Icon { name: "right"; size: 11; color: Theme.text3 }
            Txt { text: status.title; color: Theme.text3; size: Theme.small }
        }
        RowLayout {
            spacing: 12
            Txt { text: project.name ?? ""; size: Theme.hero; bold: true; Layout.maximumWidth: title.parent.width - 200 }
            Pill {
                id: statusPill
                objectName: "projectStatus"
                Layout.topMargin: 4
                dot: true
                implicitHeight: 24
                text: status.title + "  ▾"
                tint: status.color
                Hover {}
                TapHandler { id: statusTap }
            }
        }
    }
    Scroller {
        id: left
        anchors { left: parent.left; leftMargin: 30; top: title.bottom; topMargin: 12; bottom: parent.bottom; bottomMargin: 18 }
        width: 370
        Column {
            width: left.width
            spacing: 10
            Rectangle {
                width: parent.width
                height: spec.height + 2
                radius: 11
                color: Theme.card
                border.color: Theme.borderStrong
                Column {
                    id: spec
                    x: 1; y: 1
                    width: parent.width - 2
                    Rectangle {
                        width: parent.width
                        height: 42
                        topLeftRadius: 10
                        topRightRadius: 10
                        color: Theme.header
                        Txt { x: 15; anchors.verticalCenter: parent.verticalCenter; mono: true; bold: true; size: Theme.small; color: Theme.accentText; text: "SPEC SHEET · " + (project.code ?? "") }
                        IconBtn {
                            id: edit
                            anchors { right: parent.right; rightMargin: 7; verticalCenter: parent.verticalCenter }
                            glyph: "edit"; tip: "Edit details"; tint: hovered ? Theme.accent : Theme.accentText
                        }
                    }
                    SpecRowForm { id: currentRow; label: "CURRENT VERSION"; value: project.currentVersion ?? ""; empty: "not released yet" }
                    SpecRowForm { id: nextRow; label: "NEXT VERSION"; value: project.nextVersion ?? ""; empty: "not set"; tint: Theme.orange }
                    SpecRowForm {
                        id: repoRow
                        label: "GITHUB"; value: repoName; empty: "Add a link…"; tint: Theme.accent
                        glyph: project.repo ? "link" : "plus"
                        tip: project.repo ? "Open " + project.repo : ""
                    }
                    SpecRowForm {
                        id: folderRow
                        label: "FOLDER"; value: folder; empty: "Choose a folder…"; tint: Theme.accent
                        mono: true
                        glyph: "folder"
                        tip: folder ? folder + "\nClick to choose another folder" : ""
                    }
                }
            }
            RowLayout {
                width: parent.width
                spacing: 10
                Btn { id: openFolder; objectName: "openFolder"; implicitHeight: 40; implicitWidth: 130; glyph: "folder"; text: "Open folder" }
                CopyBtn { visible: !!session; objectName: "copySession"; Layout.fillWidth: true; implicitHeight: 40; session: left.parent.session; label: "Copy session command" }
                Btn { id: setUp; visible: !session; objectName: "setUpSession"; Layout.fillWidth: true; implicitHeight: 40; look: "primary"; glyph: "plus"; text: "Set up session command" }
            }
            Txt { width: parent.width; text: sessionText; color: Theme.text3; size: Theme.small }
            Txt { visible: text !== ""; width: parent.width; text: project.summary ?? ""; color: Theme.text2; wrapMode: Text.Wrap; topPadding: 4 }
        }
    }
    Item {
        anchors { left: left.right; leftMargin: 30; right: parent.right; rightMargin: 30; top: left.top; bottom: left.bottom }
        Tabs { id: tabBar; options: tabs; value: tab }
        Swap { id: swap; page: tab; anchors { fill: parent; topMargin: 48 } }
    }
}
