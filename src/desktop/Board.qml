pragma ComponentBehavior: Bound
import QtQuick

Rectangle {
    id: root
    required property var sessions
    required property bool busy
    required property string notice
    signal requested
    readonly property var labels: ["Needs input", "Running", "Finished", "Failed", "Stopped"]
    readonly property var tones: ["#94520c", "#126054", "#4057a8", "#a33044", "#5c6572"]
    readonly property var tints: ["#ffebc8", "#d7f2e8", "#e4e8ff", "#fce1e6", "#e8eaef"]
    readonly property var jobs: ["Review signup flow", "Build navigation", "Check typography", "Run checkout tests", "Export icons", "Index project files"]
    readonly property var reasons: ["Waiting for a decision in the sample trace. Replay cannot approve a request.", "The last event reported work in progress.", "Execution finished. No verification evidence was recorded.", "The session reported a failure. Late completion events were ignored.", "The session stopped before completion."]
    readonly property var selected: list.currentItem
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
        color: "#607082"
    }
    component Bot: Rectangle {
        required property color shell
        color: shell
        radius: width * 0.31
        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.77
            height: parent.height * 0.52
            radius: height / 2
            color: "#172839"
            Row {
                anchors.centerIn: parent
                spacing: parent.width * 0.2
                Repeater {
                    model: 2
                    Rectangle {
                        width: parent.parent.width * 0.095
                        height: width * 1.8
                        radius: width
                        color: "#eafff9"
                    }
                }
            }
        }
    }
    Rectangle {
        width: parent.width
        height: 68
        color: "#172638"
        Bot { x: 32; y: 17; width: 36; height: 34; shell: "#78e1c5" }
        Label { x: 82; height: parent.height; text: "Software Factory"; color: "white"; font.pixelSize: 18; font.weight: Font.DemiBold }
        Caption { anchors.right: parent.right; anchors.rightMargin: 36; height: parent.height; text: "●   OFFLINE REPLAY"; color: "#89e5c9" }
    }
    Label { x: 34; y: 94; text: "Session monitor"; font.pixelSize: 29; font.bold: true }
    Label { x: 35; y: 137; text: list.count + " sample sessions   /   2 simulated providers"; color: "#526379" }
    Rectangle {
        id: replay
        objectName: "replay"
        anchors.right: parent.right
        anchors.rightMargin: 34
        y: 106
        width: 156
        height: 42
        radius: 10
        activeFocusOnTab: true
        enabled: !root.busy
        Accessible.role: Accessible.Button
        Accessible.name: "Replay sample"
        Accessible.onPressAction: root.requested()
        Keys.onSpacePressed: root.requested()
        Keys.onReturnPressed: root.requested()
        color: hover.hovered ? "#115147" : "#146b5b"
        border.width: activeFocus ? 3 : 0
        border.color: "#74d8c1"
        Label { anchors.centerIn: parent; text: root.busy ? "Loading…" : "↻   Replay sample"; font.weight: Font.DemiBold; color: "white" }
        TapHandler { onTapped: root.requested() }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    }
    Rectangle {
        id: left
        x: 34
        y: 180
        width: parent.width * 0.61
        height: root.height - 236
        radius: 16
        color: "white"
        border.color: "#dfe5eb"
        Caption { x: 24; y: 19; text: "TASK" }
        Caption { x: parent.width * 0.52; y: 19; text: "PROVIDER" }
        Caption { x: parent.width - 144; y: 19; text: "STATUS" }
        ListView {
            id: list
            objectName: "roster"
            x: 9
            y: 46
            width: parent.width - 18
            height: parent.height - 56
            model: root.sessions
            focus: true
            activeFocusOnTab: true
            clip: true
            onCountChanged: if (count > 0 && currentIndex < 0) currentIndex = 0
            delegate: Rectangle {
                id: entry
                required property int index
                required property int phase
                required property int identity
                required property string provider
                required property bool connected
                readonly property int tone: connected ? phase : 4
                readonly property string job: root.jobs[index] ?? "Sample task"
                readonly property string stateLabel: connected ? root.labels[phase] : "Disconnected"
                readonly property color accent: ["#ffc167","#6ed5b6","#a2aff9","#ff99a9","#9cb3cf","#a7d7ee"][index % 6]
                width: list.width
                height: list.height / 6
                color: ListView.isCurrentItem ? "#ecf8f4" : hot.hovered ? "#f5f7fa" : "transparent"
                border.color: ListView.isCurrentItem && list.activeFocus ? "#39957c" : "transparent"
                radius: 10
                Accessible.role: Accessible.ListItem
                Accessible.name: job + ", " + provider + " " + identity + ", " + stateLabel
                Accessible.selected: ListView.isCurrentItem
                Bot { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 33; height: 30; shell: entry.accent }
                Label { x: 59; height: parent.height; text: entry.job; font.weight: Font.DemiBold }
                Label { x: left.width * 0.52 - 9; height: parent.height; text: entry.provider + "  #" + entry.identity; color: "#55657b" }
                Rectangle {
                    x: parent.width - 136
                    anchors.verticalCenter: parent.verticalCenter
                    height: 27
                    width: status.implicitWidth + 21
                    color: root.tints[entry.tone]
                    radius: 14
                    Label { id: status; anchors.centerIn: parent; text: entry.stateLabel; color: root.tones[entry.tone]; font.weight: Font.Medium; font.pixelSize: 12 }
                }
                HoverHandler { id: hot; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: { list.currentIndex = entry.index; list.forceActiveFocus() } }
            }
        }
    }
    Rectangle {
        anchors.left: left.right
        anchors.leftMargin: 18
        anchors.right: parent.right
        anchors.rightMargin: 34
        y: left.y
        height: left.height
        color: "white"
        radius: 16
        border.color: "#dfe5eb"
        Caption { x: 23; y: 19; text: "SESSION DETAILS" }
        Bot { x: 23; y: 54; width: 61; height: 55; shell: root.selected?.accent ?? "#cad5e1" }
        Label { x: 23; y: 128; font.pixelSize: 21; font.bold: true; text: root.selected?.job ?? root.notice }
        Label { x: 23; y: 162; color: "#55657b"; text: root.selected ? root.selected.provider + "  #" + root.selected.identity + "    /    " + root.selected.stateLabel : "" }
        Label {
            x: 23
            y: 205
            width: parent.width - 46
            wrapMode: Text.WordWrap
            lineHeight: 1.3
            color: "#405169"
            text: root.selected ? (root.selected.connected ? root.reasons[root.selected.phase] : "Connection lost. Last known state was running. Current outcome unknown.") : ""
        }
        Rectangle { x: 23; y: parent.height - 86; height: 1; width: parent.width - 46; color: "#dfe5eb" }
        Caption { x: 23; y: parent.height - 66; text: "VERIFICATION" }
        Label { x: 23; y: parent.height - 43; text: "No checks recorded"; font.weight: Font.DemiBold }
    }
    Label { x: 35; y: parent.height - 37; text: "↑ ↓   Select session      Tab   Switch focus"; color: "#526379"; font.pixelSize: 13 }
    Label { anchors.right: parent.right; anchors.rightMargin: 35; y: parent.height - 37; text: root.notice; color: "#526379"; font.pixelSize: 13 }
}
