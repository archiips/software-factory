pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property string project
    property var record: ({})
    readonly property string honest: record.missed > 0 ? "The app called " + record.called + " safe before, and you changed, closed or undid " + record.missed + "." : ""
    signal chosen(bool on)
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "Let the app merge"
    Theme { id: theme }
    Column {
        id: body
        width: parent.width
        spacing: 14
        Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: "Let the app merge safe work on " + page.project + "?" }
        Repeater {
            model: ["You merged the last five pull requests as they were.", page.honest, "The app still waits for you on sign-in, payments, stored data, packages, and anything it isn't sure about.", "If merging puts this project online, that will happen by itself too.", "You can undo a merge, or stop all merging at any time."]
            Copy { required property string modelData; visible: modelData !== ""; width: body.width; wrapMode: Text.WordWrap; color: theme.quiet; text: modelData }
        }
        Row {
            topPadding: 6
            spacing: 10
            Pill { objectName: "trusted"; primary: true; focus: true; text: "Merge safe work"; onClicked: page.chosen(true) }
            Pill { objectName: "untrusted"; text: "Keep asking me"; onClicked: page.chosen(false) }
        }
    }
}
