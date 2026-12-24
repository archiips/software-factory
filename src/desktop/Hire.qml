pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property string project
    required property string maker
    signal closed
    signal agreed
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "Use " + maker
    Theme { id: theme }
    Column {
        id: body
        width: parent.width
        spacing: 14
        Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: "Use " + page.maker + " on " + page.project + "?" }
        Repeater {
            model: ["Real bots will read this project's code and do the work. The code is sent to " + page.maker + ".", "It uses your own " + page.maker + " account and counts toward its limits.", "Bots work in copies, with no internet. They can't open .env files or anything else on this Mac.", "Your project only changes when you press Add to project."]
            Copy { required property string modelData; width: body.width; wrapMode: Text.WordWrap; color: theme.quiet; text: modelData }
        }
        Row {
            topPadding: 6
            spacing: 10
            Pill { objectName: "agree"; primary: true; focus: true; text: "Use " + page.maker; onClicked: page.agreed() }
            Pill { objectName: "decline"; text: "Not now"; onClicked: page.closed() }
        }
    }
}
