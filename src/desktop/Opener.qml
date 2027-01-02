import QtQuick
import QtQuick.Dialogs

FileDialog {
    id: dialog
    signal chosen(list<url> files)
    signal dismissed
    title: "Choose pictures, videos, sounds or documents"
    fileMode: FileDialog.OpenFiles
    Component.onCompleted: open()
    onAccepted: chosen(selectedFiles)
    onRejected: dismissed()
}
