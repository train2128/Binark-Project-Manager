import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

// A date stored as "YYYY-MM-DD". Empty means no date.
Btn {
    id: d
    property string value
    property int month: new Date().getMonth()
    property int year: new Date().getFullYear()
    text: value ? Ui.day(value) : "No date"
    glyph: "calendar"
    implicitHeight: 36
    function step(n) {
        const t = new Date(year, month + n, 1)
        month = t.getMonth()
        year = t.getFullYear()
    }
    onClicked: {
        if (value) {
            year = Number(value.slice(0, 4))
            month = Number(value.slice(5, 7)) - 1
        }
        pop.open()
    }
    Popup {
        id: pop
        y: d.height + 4
        width: 264
        padding: 12
        background: Card { lifted: true }
        contentItem: ColumnLayout {
            spacing: 6
            RowLayout {
                IconBtn { glyph: "left"; tip: "Previous month"; onClicked: d.step(-1) }
                Txt {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    font.weight: Font.DemiBold
                    text: new Date(d.year, d.month, 1).toLocaleDateString(Qt.locale(), "MMMM yyyy")
                }
                IconBtn { glyph: "right"; tip: "Next month"; onClicked: d.step(1) }
            }
            DayOfWeekRow {
                Layout.fillWidth: true
                delegate: Txt {
                    required property string shortName
                    text: shortName; font.pixelSize: Theme.tiny; color: Theme.text3; horizontalAlignment: Text.AlignHCenter
                }
            }
            MonthGrid {
                id: grid
                Layout.fillWidth: true
                month: d.month
                year: d.year
                delegate: Rectangle {
                    id: cell
                    required property var model
                    readonly property string iso: Qt.formatDate(new Date(model.year, model.month, model.day), "yyyy-MM-dd")
                    implicitWidth: 32
                    implicitHeight: 30
                    radius: 7
                    color: iso === d.value ? Theme.accent : hover.hovered ? Theme.hover : "transparent"
                    Txt {
                        anchors.centerIn: parent
                        text: cell.model.day
                        color: cell.iso === d.value ? Theme.accentText : cell.model.month === d.month ? Theme.text : Theme.text3
                        font.weight: cell.iso === Ui.today() ? Font.Bold : Font.Normal
                    }
                    HoverHandler { id: hover }
                    TapHandler { onTapped: { d.value = cell.iso; pop.close() } }
                }
            }
            Btn { text: "Clear date"; look: "ghost"; Layout.fillWidth: true; onClicked: { d.value = ""; pop.close() } }
        }
    }
}
