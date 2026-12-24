pragma ComponentBehavior: Bound
import QtQuick
import QtQml.Models

Item {
    id: root
    required property var sessions
    required property bool busy
    required property string notice
    signal requested
    readonly property var labels: ["Needs you", "Running", "Finished", "Failed", "Stopped", "Disconnected"]
    readonly property var jobs: ["Review signup flow", "Build navigation", "Check typography", "Run checkout tests", "Export icons", "Index project files"]
    readonly property var reasons: ["Waiting for a decision in the sample. Replay cannot approve a request.", "The last event reported work in progress.", "The work finished. Nothing has checked the result yet.", "The session reported a failure. Later completion events were ignored.", "The session stopped before it finished.", "Connection lost while running. The current outcome is unknown."]
    readonly property var selected: list.currentItem
    readonly property var tally: {
        let counts = [0, 0, 0, 0, 0, 0]
        for (let i = 0; i < states.count; ++i) {
            let entry = states.objectAt(i) as Standing
            if (entry)
                counts[entry.tone]++
        }
        return counts
    }
    readonly property string headline: tally[0] === 0 ? "Nothing needs you." : tally[0] === 1 ? "1 session needs you." : tally[0] + " sessions need you."
    readonly property string breakdown: labels.map((label, i) => tally[i] + " " + label.toLowerCase()).filter((text, i) => i > 0 && tally[i] > 0).join(", ")
    component Standing: QtObject {
        required property int phase
        required property bool connected
        readonly property int tone: connected ? phase : 5
    }
    Theme { id: theme }
    Instantiator {
        id: states
        model: root.sessions
        delegate: Standing {}
    }
    Copy { x: 40; y: 84; text: root.headline; font.pixelSize: 38; font.weight: Font.Medium; font.letterSpacing: -1.4 }
    Copy { x: 41; y: 136; text: root.breakdown; font.pixelSize: 16; color: theme.quiet }
    Pill {
        objectName: "replay"
        anchors.right: parent.right
        anchors.rightMargin: 40
        y: 92
        enabled: !root.busy
        text: root.busy ? "Loading…" : "Replay sample"
        onClicked: root.requested()
    }
    ListView {
        id: list
        objectName: "roster"
        x: 28
        y: 182
        width: Math.round(parent.width * 0.56)
        height: root.height - y - 92
        model: root.sessions
        focus: true
        activeFocusOnTab: true
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        onCountChanged: if (count > 0 && currentIndex < 0) currentIndex = 0
        delegate: Rectangle {
            id: entry
            required property int index
            required property int phase
            required property int identity
            required property string provider
            required property bool connected
            readonly property int tone: connected ? phase : 5
            readonly property string job: root.jobs[index] ?? "Sample task"
            readonly property color accent: theme.shells[index % theme.shells.length]
            width: list.width
            height: Math.min(76, list.height / Math.max(6, list.count))
            radius: 14
            color: ListView.isCurrentItem ? theme.panel : hot.hovered ? "#80ffffff" : "transparent"
            border.width: ListView.isCurrentItem && list.activeFocus ? 2 : 1
            border.color: ListView.isCurrentItem ? (list.activeFocus ? theme.focus : theme.line) : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: job + ", " + provider + " " + identity + ", " + root.labels[tone]
            Accessible.selected: ListView.isCurrentItem
            Bot { x: 14; anchors.verticalCenter: parent.verticalCenter; height: 34; shell: entry.accent; awake: entry.tone < 2 }
            Copy { x: 70; anchors.bottom: parent.verticalCenter; text: entry.job; font.pixelSize: 15; font.weight: Font.Medium }
            Copy { x: 70; anchors.top: parent.verticalCenter; anchors.topMargin: 1; text: entry.provider + " #" + entry.identity; font.pixelSize: 13; color: theme.quiet }
            Rectangle {
                anchors.right: parent.right
                anchors.rightMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                width: status.implicitWidth + 24
                height: 28
                radius: 14
                color: entry.tone === 0 ? theme.attentionTint : "transparent"
                Copy { id: status; anchors.centerIn: parent; text: root.labels[entry.tone]; font.pixelSize: 13; font.weight: entry.tone === 0 || entry.tone === 3 ? Font.Medium : Font.Normal; color: entry.tone === 0 ? theme.attention : entry.tone === 3 ? theme.danger : theme.quiet }
            }
            HoverHandler { id: hot; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: { list.currentIndex = entry.index; list.forceActiveFocus() } }
        }
    }
    Rectangle {
        id: details
        anchors.left: list.right
        anchors.leftMargin: 28
        anchors.right: parent.right
        anchors.rightMargin: 40
        y: list.y
        height: list.height
        radius: 22
        color: theme.panel
        border.color: theme.line
        clip: true
        Bot {
            id: figure
            objectName: "figure"
            anchors.horizontalCenter: parent.horizontalCenter
            y: 18
            height: Math.max(96, details.height * 0.4)
            whole: true
            shell: root.selected?.accent ?? theme.shells[4]
            awake: (root.selected?.tone ?? 4) < 2
            raised: root.selected?.tone === 0
        }
        Column {
            x: 26
            anchors.top: figure.bottom
            anchors.topMargin: 18
            width: parent.width - 52
            spacing: 6
            Copy { width: parent.width; title: true; text: root.selected?.job ?? root.notice; elide: Text.ElideRight }
            Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: root.selected ? root.reasons[root.selected.tone] : "" }
        }
        Copy { x: 26; anchors.bottom: parent.bottom; anchors.bottomMargin: 20; text: "No checks recorded"; font.weight: Font.Medium }
    }
    Copy { x: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: "↑ ↓ to choose, Tab to move"; font.pixelSize: 13; color: theme.quiet }
    Copy { anchors.right: parent.right; anchors.rightMargin: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: root.notice; font.pixelSize: 13; color: theme.quiet }
}
