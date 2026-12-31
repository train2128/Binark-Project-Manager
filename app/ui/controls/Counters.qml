import QtQuick

// Open work per type, e.g. 6 tasks, 2 bugs, 3 upgrades.
Row {
    id: r
    property string project
    spacing: 11
    Repeater {
        model: Theme.types
        Row {
            id: one
            required property var modelData
            readonly property int n: Workspace.live.count("openItems", { project: r.project, type: modelData.key })
            visible: n > 0
            spacing: 4
            Icon { name: one.modelData.key; color: one.modelData.color; size: 13; anchors.verticalCenter: parent.verticalCenter }
            Txt { text: one.n; size: Theme.small; strong: true; color: Theme.text2 }
        }
    }
}
