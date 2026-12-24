pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: page
    required property var panel
    readonly property var state: panel.state
    readonly property bool asking: !!state.key
    readonly property bool reviewing: !!state.evidence
    color: "#f3f5f7"
    component Label: Text {
        textFormat: Text.PlainText
        font.pixelSize: 14
        color: "#1c2938"
        verticalAlignment: Text.AlignVCenter
    }
    component Caption: Label {
        font.pixelSize: 11
        font.letterSpacing: 1.1
        font.weight: Font.DemiBold
        color: "#526379"
    }
    component Action: Button {
        id: btn
        property bool primary: false
        height: 40
        width: 146
        opacity: enabled ? 1 : 0.5
        background: Rectangle {
            radius: 9
            color: btn.primary ? (btn.hovered ? "#105449" : "#146b5b") : (btn.hovered ? "#dfebed" : "#edf2f4")
            border.color: btn.visualFocus ? "#178c79" : "transparent"
            border.width: 2
        }
        contentItem: Label {
            text: btn.text
            font.weight: Font.DemiBold
            color: btn.primary ? "white" : "#233849"
            horizontalAlignment: Text.AlignHCenter
        }
    }
    Rectangle {
        width: parent.width
        height: 68
        color: "#172638"
        Label { x: 34; height: parent.height; text: "Software Factory"; color: "white"; font.pixelSize: 18; font.weight: Font.DemiBold }
        Caption { anchors.right: parent.right; anchors.rightMargin: 36; height: parent.height; text: "●   LIVE CHECKS"; color: "#89e5c9" }
    }
    Label { x: 34; y: 94; text: "Provider checks"; font.pixelSize: 29; font.bold: true }
    Label { x: 35; y: 137; text: "Each run uses a fresh temporary folder and your signed-in CLI. Provider usage applies."; color: "#526379" }
    Rectangle {
        id: tasks
        x: 34
        y: 180
        width: Math.round(parent.width * 0.48)
        height: page.height - 220
        radius: 16
        color: "white"
        border.color: "#dfe5eb"
        Column {
            x: 24
            y: 24
            width: parent.width - 48
            spacing: 14
            Caption { text: "01    /    RESPONSE CHECK" }
            Label { text: "Return a token in uppercase"; font.pixelSize: 20; font.bold: true }
            Label { text: "Send a random sample. Compare the result locally, then review the match."; width: parent.width; wrapMode: Text.WordWrap; color: "#526379"; lineHeight: 1.25 }
            Row {
                spacing: 12
                Action { text: "Run Codex"; primary: true; enabled: !page.panel.busy; onClicked: page.panel.start(0) }
                Action { text: "Run Claude Code"; primary: true; enabled: !page.panel.busy; onClicked: page.panel.start(1) }
            }
            Rectangle { width: parent.width; height: 1; color: "#dde5eb" }
            Caption { text: "02    /    CODEX ONLY" }
            Label { text: "Test a permission request"; font.pixelSize: 20; font.bold: true }
            Label { text: "Review one command to create an empty marker file. The folder is removed after the run."; width: parent.width; wrapMode: Text.WordWrap; color: "#526379"; lineHeight: 1.25 }
            Action { text: "Request approval"; enabled: !page.panel.busy; onClicked: page.panel.start(2) }
        }
    }
    Rectangle {
        anchors.left: tasks.right
        anchors.leftMargin: 18
        anchors.right: parent.right
        anchors.rightMargin: 34
        y: tasks.y
        height: tasks.height
        radius: 16
        color: "white"
        border.color: "#dfe5eb"
        Column {
            x: 24
            y: 24
            width: parent.width - 48
            spacing: 14
            Caption { text: page.state.owner ? ("DISPOSABLE   /   " + page.state.owner) : "SESSION DETAILS" }
            Label {
                width: parent.width
                font.pixelSize: 20
                font.bold: true
                wrapMode: Text.WordWrap
                text: page.state.status || (page.state.history ? "Last recorded run" : "Ready for a check")
                Accessible.role: Accessible.StaticText
            }
            Label {
                width: parent.width
                wrapMode: Text.WrapAnywhere
                lineHeight: 1.25
                color: "#526379"
                text: page.asking ? ("One command only   ·   " + page.state.action + "\n\n" + page.state.directory) :
                    page.state.unguided ? "This agent has no tested way to receive the project rules. Its result will still be checked locally." :
                    page.reviewing ? ("Expected and received   ·   " + page.state.output + "\n\nConfirm only if this satisfies the uppercase task. Starting another run leaves this one unreviewed.") :
                    page.state.history || (page.panel.busy ? "Waiting for provider events…" : "Choose a check on the left. Live calls start only when you press a run button.")
            }
            Row {
                visible: page.asking
                spacing: 12
                Action { text: "Deny"; onClicked: page.panel.decide(page.state.key, false) }
                Action { text: "Allow once"; primary: true; onClicked: page.panel.decide(page.state.key, true) }
            }
            Action { visible: !!page.state.unguided; width: 174; text: "Start without rules"; onClicked: page.panel.acknowledge() }
            Action { visible: page.reviewing; text: "Confirm match"; primary: true; onClicked: page.panel.confirm(page.state.evidence) }
            Action { visible: page.panel.busy && !!page.state.owner; text: "Stop local run"; onClicked: page.panel.cancel() }
        }
    }
}
