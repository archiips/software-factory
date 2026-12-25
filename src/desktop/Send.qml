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
            model: ["Everything GitHub doesn't have yet, " + page.files + (page.files === 1 ? " file" : " files") + ", goes to a new branch on " + page.repo + ".", "A pull request opens that says what changed and who checked it. " + (page.adding ? "Your main branch and the files on this Mac stay the same until you merge." : "Your main branch there stays the same until you merge."), "The app looks for passwords and keys first, and stops if it finds one."]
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
