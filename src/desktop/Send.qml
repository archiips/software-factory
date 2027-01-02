pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property string repo
    required property int files
    required property bool adding
    signal closed
    signal kept
    signal agreed
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "Send to GitHub"
    Theme { id: theme }
    Column {
        id: body
        width: parent.width
        spacing: 14
        Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: page.adding ? "Open a pull request?" : "Send it to GitHub?" }
        Repeater {
            model: [page.files + (page.files === 1 ? " file goes" : " files go") + " to a new branch on " + page.repo + ".", "Nothing in your main branch changes until you merge.", "It stops if it finds a password or key."]
            Copy { required property string modelData; width: body.width; wrapMode: Text.WordWrap; color: theme.quiet; text: modelData }
        }
        Row {
            topPadding: 6
            spacing: 10
            Pill { objectName: "carry"; primary: true; focus: true; text: page.adding ? "Open it" : "Send"; onClicked: page.agreed() }
            Pill { objectName: "keep"; visible: page.adding; text: "Only add it here"; onClicked: page.kept() }
            Pill { objectName: "wait"; text: "Not now"; onClicked: page.closed() }
        }
    }
}
