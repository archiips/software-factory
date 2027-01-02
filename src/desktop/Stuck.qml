import QtQuick

Window {
    id: shell
    required property int shelf
    required property string folder
    readonly property var words: [
        ["", ""],
        ["This copy of the app is too old", "Your work was saved by a newer Software Factory. Open that one instead. Nothing was changed."],
        ["Your saved work can't be opened", "A file is damaged, or another program is using it. Nothing was changed."],
        ["There's no room to update safely", "The app copies your work before updating it, and the copy couldn't be saved. Free up some space and open the app again. Nothing was changed."],
        ["The update didn't finish", "Your work from before the update is safe in a copy. Open the app again to retry."]
    ]
    property bool darkMode: Qt.application.arguments.includes("--dark")
    width: 520
    height: 400
    minimumWidth: 460
    minimumHeight: 380
    visible: true
    title: "Software Factory"
    onSceneGraphError: Qt.exit(7)
    color: theme.page
    Theme { id: theme }
    Column {
        anchors.centerIn: parent
        width: parent.width - 80
        spacing: 16
        Bot { anchors.horizontalCenter: parent.horizontalCenter; height: 84; awake: false }
        Copy {
            objectName: "headline"
            width: parent.width
            title: true
            text: shell.words[shell.shelf][0]
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        Copy {
            objectName: "reason"
            width: parent.width
            text: shell.words[shell.shelf][1]
            color: theme.quiet
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12
            Pill { objectName: "files"; text: shell.shelf === 4 ? "Show the copy" : "Show my files"; onClicked: Qt.openUrlExternally(shell.folder) }
            Pill { objectName: "quit"; text: "Quit"; primary: true; focus: true; onClicked: Qt.quit() }
        }
    }
}
