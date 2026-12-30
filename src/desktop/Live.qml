pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: page
    required property var panel
    readonly property var state: panel.state
    readonly property bool asking: !!state.key
    readonly property bool reviewing: !!state.evidence
    readonly property bool choosing: asking || !!state.unguided
    Theme { id: theme }
    Copy { x: 40; y: 84; text: "Check your agents."; hero: true }
    Copy { x: 41; y: 136; text: "Each run uses a fresh temporary folder and your signed-in CLI. It counts toward your usage."; font.pixelSize: 16; color: theme.quiet }
    Column {
        id: tasks
        x: 40
        y: 194
        width: Math.round(parent.width * 0.44)
        spacing: 10
        Copy { title: true; text: "Return a token in uppercase" }
        Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: "The agent gets a random token. The app compares the answer, then you confirm the match." }
        Row {
            spacing: 10
            topPadding: 6
            Repeater {
                model: page.panel.hands
                Pill { required property int index; required property string modelData; text: "Run " + modelData; primary: true; enabled: !page.panel.busy; onClicked: page.panel.start(index) }
            }
        }
        Item { width: 1; height: 18 }
        Copy { title: true; text: "Test a permission request" }
        Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: page.panel.hands[0] + " asks to create one empty file. You allow or deny it. The folder is removed after the run." }
        Item {
            width: ask.width
            height: 46
            Pill { id: ask; y: 6; text: "Request approval"; enabled: !page.panel.busy; onClicked: page.panel.start(2) }
        }
    }
    Rectangle {
        id: details
        anchors.left: tasks.right
        anchors.leftMargin: 40
        anchors.right: parent.right
        anchors.rightMargin: 40
        y: 182
        height: page.height - y - 92
        radius: 22
        color: theme.panel
        border.color: page.choosing ? theme.shells[0] : theme.line
        border.width: page.choosing ? 2 : 1
        clip: true
        Bot {
            id: figure
            objectName: "figure"
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(14, (words.y - height) / 2)
            height: Math.max(80, Math.min(176, details.height - words.height - 54))
            whole: true
            shell: [theme.shells[5], "#ef7f45"][page.panel.hands.indexOf(page.state.owner)] ?? theme.shells[4]
            awake: page.panel.busy && !!page.state.owner
            raised: page.choosing
        }
        Column {
            id: words
            x: 26
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 22
            width: parent.width - 52
            spacing: 6
            Copy {
                width: parent.width
                title: true
                wrapMode: Text.WordWrap
                text: page.state.status || (page.state.history ? "Last recorded run" : "Ready when you are")
                Accessible.role: Accessible.StaticText
            }
            Copy {
                width: parent.width
                wrapMode: Text.Wrap
                color: theme.quiet
                text: page.asking ? page.state.owner + " wants to run this command once, in this folder:" :
                    page.state.unguided ? "This agent has no tested way to receive the project rules. Its result will still be checked locally." :
                    page.reviewing ? "Expected and received " + page.state.output + ". Confirm only if this satisfies the task. Starting another run leaves this one unreviewed." :
                    page.state.history || (page.panel.busy ? "Waiting for the agent to report." : page.state.owner ? page.state.owner + " is no longer running." : "Pick a check. Nothing is sent until you press a run button.")
            }
            Copy {
                objectName: "command"
                visible: page.asking
                width: parent.width
                code: true
                wrapMode: Text.WrapAnywhere
                text: page.asking ? page.state.action + "\n" + page.state.directory : ""
            }
            Row {
                visible: page.choosing || page.reviewing || (page.panel.busy && !!page.state.owner)
                spacing: 8
                topPadding: 8
                Pill { visible: page.asking; text: "Allow once"; primary: true; onClicked: page.panel.decide(page.state.key, true) }
                Pill { visible: page.asking; text: "Deny"; onClicked: page.panel.decide(page.state.key, false) }
                Pill { visible: !!page.state.unguided; text: "Start without rules"; onClicked: page.panel.acknowledge() }
                Pill { visible: page.reviewing; text: "Confirm match"; primary: true; onClicked: page.panel.confirm(page.state.evidence) }
                Pill { visible: page.panel.busy && !!page.state.owner; text: "Stop run"; onClicked: page.panel.cancel() }
            }
        }
    }
}
