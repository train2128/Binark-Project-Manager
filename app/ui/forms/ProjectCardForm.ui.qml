import QtQuick
import QtQuick.Layouts

Card {
    property var rec: ({})
    property var session: null
    property color tint
    property int total: 0
    property int done: 0
    property string versions
    property string created
    property alias more: more
    height: body.implicitHeight + (session ? 67 : 24)
    clip: false
    hotColor: tint
    Rectangle { // the coloured edge, following the card's rounded corners
        width: parent.width
        height: 14
        radius: parent.radius
        color: tint
        Rectangle { y: 4; x: 1; width: parent.width - 2; height: 12; radius: 8; color: Theme.card }
    }
    ColumnLayout {
        id: body
        x: 14; y: 14
        width: parent.width - 24
        spacing: 3
        RowLayout {
            Layout.preferredHeight: 22
            Txt { text: rec?.code ?? ""; mono: true; size: Theme.tiny; color: Theme.text3; Layout.fillWidth: true }
            Txt { text: versions; mono: true; size: Theme.tiny; color: Theme.text3; Layout.maximumWidth: body.width * 0.6 }
            IconBtn { id: more; glyph: "more"; tip: "Actions"; implicitWidth: 24; implicitHeight: 22 }
        }
        Txt { text: rec?.name ?? ""; size: Theme.name; bold: true; Layout.fillWidth: true }
        Txt { visible: text !== ""; text: rec?.summary ?? ""; color: Theme.text2; size: Theme.small; Layout.fillWidth: true }
        RowLayout {
            visible: total > 0
            Layout.topMargin: 5
            spacing: 12
            Counters { project: rec?.id ?? "" }
            Item { Layout.fillWidth: true; Layout.preferredWidth: 0 }
            Rectangle {
                Layout.preferredWidth: 80
                Layout.minimumWidth: 16
                Layout.maximumWidth: 80
                Layout.fillWidth: true
                height: 5
                radius: 3
                color: Theme.hover
                Rectangle { width: total ? parent.width * done / total : 0; height: 5; radius: 3; color: tint }
                HoverHandler { id: overBar }
                Tip { visible: overBar.hovered; text: done + " of " + total + " done" }
            }
        }
        Txt { visible: total === 0 && !session; text: created; size: Theme.tiny; color: Theme.text3 }
    }
    Item {
        visible: !!session
        width: parent.width
        height: 43
        anchors.bottom: parent.bottom
        Line { x: 1; width: parent.width - 2 }
        Icon { id: term; x: 14; anchors.verticalCenter: parent.verticalCenter; name: "terminal"; color: Theme.accent; size: 14 }
        Txt {
            anchors { left: term.right; right: copy.left; margins: 8; verticalCenter: parent.verticalCenter }
            text: session?.label ?? ""
            size: Theme.small
            strong: true
        }
        CopyBtn {
            id: copy
            session: parent.parent.session
            usual: "soft"; textSize: Theme.small
            implicitHeight: 26
            implicitWidth: 86
            anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter }
        }
    }
}
