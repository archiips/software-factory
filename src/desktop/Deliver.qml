pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property string project
    required property string repo
    signal chosen(bool on)
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "Work end to end"
    Theme { id: theme }
    Column {
        id: body
        width: parent.width
        spacing: 14
        Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: "Let the bots go end to end on " + page.project + "?" }
        Repeater {
            model: ["When all the work is done and checked, the app opens a pull request on " + page.repo + " by itself. You review it there and decide.", "It never sends to your main branch. It looks for passwords and keys first, and stops if it finds one.", "After you merge, the app updates the project on this Mac."]
            Copy { required property string modelData; width: body.width; wrapMode: Text.WordWrap; color: theme.quiet; text: modelData }
        }
        Row {
            topPadding: 6
            spacing: 10
            Pill { objectName: "end"; primary: true; focus: true; text: "Go end to end"; onClicked: page.chosen(true) }
            Pill { objectName: "stop"; text: "Ask me first"; onClicked: page.chosen(false) }
        }
    }
}
