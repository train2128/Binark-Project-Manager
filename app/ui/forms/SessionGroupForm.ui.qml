import QtQuick

// One project's sessions.
Column {
    property string name
    property color tint
    property int count: 0
    property bool titled: true
    property bool linked: false     // the title opens the project
    property alias tap: tap
    default property alias rows: rows.data
    spacing: 8
    Row {
        visible: titled
        leftPadding: 4
        spacing: 10
        Dot { size: 10; color: tint; anchors.verticalCenter: parent.verticalCenter }
        Txt {
            text: name
            size: Theme.large
            bold: true
            color: over.hovered && linked ? Theme.accent : Theme.text
            HoverHandler { id: over; cursorShape: linked ? Qt.PointingHandCursor : Qt.ArrowCursor }
            TapHandler { id: tap }
        }
        Txt { text: count; color: Theme.text3; anchors.verticalCenter: parent.verticalCenter }
    }
    Rectangle {
        width: parent.width
        height: rows.height + 2
        radius: 12
        color: Theme.card
        border.color: Theme.border
        Column { id: rows; x: 1; y: 1; width: parent.width - 2 }
    }
}
