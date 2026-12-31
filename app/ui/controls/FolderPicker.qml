import QtQuick
import QtQuick.Dialogs

// The system's own window for choosing a folder.
FolderDialog {
    signal picked(string path)
    title: "Choose the project folder"
    function pick(path) {
        currentFolder = Platform.folderUrl(path)
        open()
    }
    onAccepted: picked(Platform.folderPath(selectedFolder))
}
