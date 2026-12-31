import QtQuick
import QtQuick.Layouts

Sheet {
    id: s
    title: "Settings"
    acceptText: "Done"
    cancellable: false
    onAccepted: close()
    onClosed: Platform.deviceName = form.device.text
    FolderPicker { id: picker; title: "Choose an empty folder"; onPicked: path => Ui.check(Mirror.moveTo(path)) }
    SettingsForm {
        id: form
        Layout.fillWidth: true
        windows: Platform.windows
        hotkeyHelp: Platform.hotkeyHelp
        dataFolder: Platform.dataFolder
        version: Platform.version
        device.text: Platform.deviceName
        look.value: Platform.theme
        look.onPicked: key => Platform.theme = key
        shell.value: Platform.shell
        shell.onPicked: key => Platform.shell = key
        tray.checked: Platform.closeToTray
        tray.onToggled: Platform.closeToTray = tray.checked
        tablet.options: (Platform.windows ? [{ key: "auto", title: "Auto" }] : []).concat([{ key: "on", title: "On" }, { key: "off", title: "Off" }])
        tablet.value: Platform.windows ? Platform.tabletSetting : Platform.tablet ? "on" : "off"
        tablet.onPicked: key => Platform.tabletSetting = key

        mirror.checked: Mirror.enabled
        mirror.onToggled: Mirror.enabled = mirror.checked
        mirrorFolder.text: Mirror.folder
        mirrorText: Mirror.status
        mirrorFailed: Mirror.state === "error"
        pickMirror.onClicked: picker.pick(Mirror.folder)
        openMirror.onClicked: Ui.check(Platform.openFolder(Mirror.folder))
        copyPrompt.onClicked: Ui.copyPrompt("")
        openData.onClicked: Ui.check(Platform.openFolder(Platform.dataFolder))
    }
}
