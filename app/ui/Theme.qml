pragma Singleton
import QtQuick

// The names the interface uses for the values in theme/theme.json. Change a look there, not here.
QtObject {
    readonly property bool dark: Platform.theme === "night"
    // Tablet mode: the shared controls grow so a finger hits them.
    readonly property bool touch: Platform.tablet
    readonly property var all: ThemeFile.colors
    readonly property int n: dark ? 1 : 0

    readonly property color bg: all.bg[n]
    readonly property color grid: all.grid[n]
    readonly property color gridMajor: all.gridMajor[n]
    readonly property color top: all.top[n]
    readonly property color column: all.column[n]
    readonly property color card: all.card[n]
    readonly property color field: all.field[n]
    readonly property color hover: all.hover[n]
    readonly property color selected: all.selected[n]
    readonly property color border: all.border[n]
    readonly property color borderStrong: all.borderStrong[n]
    readonly property color text: all.text[n]
    readonly property color text2: all.text2[n]
    readonly property color text3: all.text3[n]
    readonly property color textInverse: all.textInverse[n]
    readonly property color accentText: all.accentText[n]
    readonly property color accent: all.accent[n]
    readonly property color orange: all.orange[n]
    readonly property color ok: all.ok[n]
    readonly property color danger: all.danger[n]
    readonly property color codeBg: all.codeBg[n]
    readonly property color codeText: all.codeText[n]
    readonly property color header: all.header[n]
    readonly property color shadow: all.shadow[n]
    readonly property color veil: all.veil[n]
    readonly property color veilSoft: all.veilSoft[n]
    readonly property color idea: all.idea[n]
    readonly property color active: all.active[n]
    readonly property color waiting: all.waiting[n]
    readonly property color archived: all.archived[n]
    readonly property color task: all.task[n]
    readonly property color feedback: all.feedback[n]
    readonly property color upgrade: all.upgrade[n]

    readonly property string font: ThemeFile.fonts.text
    readonly property string mono: ThemeFile.fonts.mono
    // Text sizes
    readonly property int label: ThemeFile.sizes.label
    readonly property int tiny: ThemeFile.sizes.tiny
    readonly property int small: ThemeFile.sizes.small
    readonly property int normal: ThemeFile.sizes.normal
    readonly property int large: ThemeFile.sizes.large
    readonly property int name: ThemeFile.sizes.name
    readonly property int heading: ThemeFile.sizes.heading
    readonly property int title: ThemeFile.sizes.title
    readonly property int hero: ThemeFile.sizes.hero
    // Corners, and how long animations take
    readonly property int radius: ThemeFile.sizes.radius
    readonly property int cardRadius: ThemeFile.sizes.cardRadius
    readonly property int panelRadius: ThemeFile.sizes.panelRadius
    readonly property int quick: ThemeFile.sizes.quick
    readonly property int slide: ThemeFile.sizes.slide

    readonly property url logo: dark ? "qrc:/theme/images/logo_white.png" : "qrc:/theme/images/logo_black.png"
    readonly property url logoColored: "qrc:/theme/images/logo_colored.png"

    // The fixed choices, each with its name and colour
    readonly property var statuses: [
        { key: "idea", title: "Idea", color: idea },
        { key: "active", title: "Active", color: active },
        { key: "waiting", title: "Waiting", color: waiting },
        { key: "archived", title: "Archived", color: archived }
    ]
    readonly property var states: [
        { key: "todo", title: "To do" },
        { key: "doing", title: "In progress" },
        { key: "testing", title: "Testing" },
        { key: "done", title: "Done" }
    ]
    readonly property var types: [
        { key: "task", title: "Task", color: task },
        { key: "bug", title: "Bug", color: danger },
        { key: "request", title: "Client request", color: orange },
        { key: "feedback", title: "Feedback", color: feedback },
        { key: "upgrade", title: "Upgrade", color: upgrade }
    ]
    readonly property var priorities: [
        { key: "low", title: "Low", color: text3 },
        { key: "normal", title: "Normal", color: waiting },
        { key: "high", title: "High", color: danger }
    ]
    readonly property var captureTypes: types.concat([
        { key: "idea", title: "Idea", color: idea },
        { key: "note", title: "Note", color: text2 }
    ])

    function find(list, key) {
        return list.find(x => x.key === key) ?? list[0]
    }
    function status(key) { return find(statuses, key) }
    function type(key) { return find(captureTypes, key) }
    function priority(key) { return find(priorities, key ?? "normal") }
}
