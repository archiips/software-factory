import QtQuick
import QtQuick.Dialogs

FolderDialog {
    id: dialog
    signal chosen(url folder)
    signal dismissed
    title: "Choose a project folder"
    Component.onCompleted: open()
    onAccepted: chosen(selectedFolder)
    onRejected: dismissed()
}
