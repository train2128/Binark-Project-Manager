import QtQuick

SessionRowForm {
    id: r
    property bool fresh: false      // just saved: glow for a moment
    command: Platform.shell ? Ui.command(session) : ""
    elsewhere: !!session.device && session.device !== Platform.deviceName
    where: (session.device ? session.device + " · " : "") + Ui.ago(session.usedAt)
    more.onClicked: menu.popup(more, 0, more.height)
    NumberAnimation on glow { running: r.fresh; from: 0.25; to: 0; duration: 1200 }
    MenuBox {
        id: menu
        MenuBox.Entry { text: "Edit"; glyph: "edit"; onTriggered: Ui.open("SessionDialog", { recordId: r.session.id }) }
        MenuBox.Entry { text: "Delete"; glyph: "trash"; tint: Theme.danger; onTriggered: Ui.removeWithUndo(r.session.id, "Session") }
    }
}
