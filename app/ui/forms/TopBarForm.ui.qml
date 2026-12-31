import QtQuick
import QtQuick.Layouts

Rectangle {
    property string page
    property int captures: 0
    property alias search: search
    property alias themeButton: themeButton
    property alias settingsButton: settingsButton
    property alias newProject: newProject
    height: 58
    color: Theme.top
    Line { anchors.bottom: parent.bottom }
    RowLayout {
        anchors { fill: parent; leftMargin: 22; rightMargin: 22 }
        spacing: 8
        Image { source: Theme.logo; mipmap: true; Layout.preferredWidth: 26; Layout.preferredHeight: 28 }
        Txt { text: "Binark"; size: Theme.heading; bold: true }
        Item { implicitWidth: 18 }
        Item {
            implicitWidth: tabs.width
            implicitHeight: 36
            Glide { target: page === "inbox" ? inboxTab : page === "sessions" ? sessionsTab : boardTab; height: 36; radius: Theme.radius; color: Theme.selected }
            Row {
                id: tabs
                spacing: 6
                NavTab { id: boardTab; text: "Board"; glyph: "board"; page: "board" }
                NavTab { id: inboxTab; text: "Inbox"; glyph: "inbox"; page: "inbox"; badge: captures }
                NavTab { id: sessionsTab; text: "Sessions"; glyph: "terminal"; page: "sessions" }
            }
        }
        Item { Layout.fillWidth: true; Layout.preferredWidth: 0 }
        Field {
            id: search
            objectName: "search"
            Layout.fillWidth: true
            Layout.preferredWidth: 290
            Layout.maximumWidth: 290
            Layout.minimumWidth: 120
            glyph: "search"
            clears: true
            placeholderText: "Search everything…  Ctrl K"
        }
        IconBtn { id: themeButton; implicitWidth: 38; implicitHeight: 36; size: 18; glyph: Theme.dark ? "sun" : "moon"; tip: Theme.dark ? "Paper theme" : "Night theme" }
        IconBtn { id: settingsButton; implicitWidth: 38; implicitHeight: 36; size: 18; glyph: "gear"; tip: "Settings" }
        Btn { id: newProject; objectName: "newProject"; text: "New project"; glyph: "plus"; look: "primary" }
    }
}
