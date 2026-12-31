import QtQuick

// A dialog that adds a record, or edits and deletes an existing one.
Sheet {
    property string kind            // item, note, meeting, ...
    property string noun            // what "... deleted" calls it
    property string recordId        // empty: a new one
    property var blank: ({})        // the starting values of a new one
    readonly property var was: recordId ? Workspace.get(recordId) : blank
    removeText: recordId ? "Delete" : ""
    function save(data) {
        if (recordId)
            Workspace.update(recordId, data)
        else
            Workspace.add(kind, data)
        close()
    }
    function remove() {
        close()
        Ui.removeWithUndo(recordId, noun)
    }
    onRemoved: remove()
}
