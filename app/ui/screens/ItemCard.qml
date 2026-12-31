import QtQuick

ItemCardForm {
    type: Theme.type(rec?.type ?? "task")
    priority: Theme.priority(rec?.priority)
    about: [rec?.release, rec?.source].filter(x => x).join(" · ")
    hot: over.hovered
    HoverHandler { id: over }
}
