pragma ComponentBehavior: Bound
import QtQuick
import QtQml.Models

Item {
    id: root
    required property var sessions
    required property bool busy
    required property string notice
    property bool office: false
    property int current: 0
    property var tasks: []
    signal requested
    readonly property var labels: ["Needs you", "Running", "Finished", "Failed", "Stopped", "Disconnected"]
    readonly property var jobs: ["Review signup flow", "Build navigation", "Check typography", "Run checkout tests", "Export icons", "Index project files"]
    readonly property var reasons: ["Waiting for a decision in the sample. Replay cannot approve a request.", "The last event reported work in progress.", "The work finished. Nothing has checked the result yet.", "The session reported a failure. Later completion events were ignored.", "The session stopped before it finished.", "Connection lost while running. The current outcome is unknown."]
    readonly property var selected: tasks[current] ?? null
    readonly property var tally: {
        let counts = [0, 0, 0, 0, 0, 0]
        for (const task of tasks)
            counts[task.tone]++
        return counts
    }
    readonly property string headline: tally[0] === 0 ? "Nothing needs you." : tally[0] === 1 ? "1 session needs you." : tally[0] + " sessions need you."
    readonly property string breakdown: labels.map((label, i) => tally[i] + " " + label.toLowerCase()).filter((text, i) => i > 0 && tally[i] > 0).join(", ")
    component Standing: QtObject {
        required property int phase
        required property bool connected
        required property int index
        required property int identity
        required property string provider
        readonly property int tone: connected ? phase : 5
        readonly property string agent: provider + " #" + identity
        readonly property string job: root.jobs[index] ?? "Sample task"
        readonly property string status: root.labels[tone]
        readonly property color accent: theme.shells[Math.max(0, index) % theme.shells.length]
        readonly property string summary: job + ", " + agent + ", " + status
    }
    function collect() {
        let found = []
        for (let i = 0; i < states.count; ++i)
            if (states.objectAt(i))
                found.push(states.objectAt(i))
        tasks = found
    }
    function step(by: int) {
        current = Math.max(0, Math.min(tasks.length - 1, current + by))
    }
    Theme { id: theme }
    Instantiator {
        id: states
        model: root.sessions
        delegate: Standing {}
        onObjectAdded: root.collect()
        onCountChanged: root.collect()
    }
    Copy { x: 40; y: 84; text: root.headline; hero: true }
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
    Room {
        id: room
        objectName: "room"
        visible: root.office
        x: 28
        y: 182
        width: list.width
        height: list.height
        tasks: root.tasks
        current: root.current
        focus: root.office
        onChosen: index => root.current = index
    }
    ListView {
        id: list
        visible: !root.office
        objectName: "roster"
        x: 28
        y: 182
        width: Math.round(parent.width * 0.56)
        height: root.height - y - 92
        model: root.tasks
        currentIndex: root.current
        keyNavigationEnabled: false
        Keys.onUpPressed: root.step(-1)
        Keys.onDownPressed: root.step(1)
        focus: !root.office
        activeFocusOnTab: true
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        delegate: Rectangle {
            id: entry
            required property int index
            required property var modelData
            readonly property int tone: modelData.tone
            readonly property bool current: root.current === index
            width: list.width
            height: Math.min(76, list.height / Math.max(6, list.count))
            radius: 14
            color: current ? theme.panel : hot.hovered ? "#80ffffff" : "transparent"
            border.width: current && list.activeFocus ? 2 : 1
            border.color: current ? (list.activeFocus ? theme.focus : theme.line) : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.summary
            Accessible.selected: current
            Bot { x: 14; anchors.verticalCenter: parent.verticalCenter; height: 34; shell: entry.modelData.accent; awake: entry.tone < 2 }
            Copy { x: 70; anchors.bottom: parent.verticalCenter; text: entry.modelData.job; font.pixelSize: 15; font.weight: Font.Medium }
            Copy { x: 70; anchors.top: parent.verticalCenter; anchors.topMargin: 1; text: entry.modelData.agent; font.pixelSize: 13; color: theme.quiet }
            Rectangle {
                anchors.right: parent.right
                anchors.rightMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                width: status.implicitWidth + 24
                height: 28
                radius: 14
                color: entry.tone === 0 ? theme.attentionTint : "transparent"
                Copy { id: status; anchors.centerIn: parent; text: entry.modelData.status; font.pixelSize: 13; font.weight: entry.tone === 0 || entry.tone === 3 ? Font.Medium : Font.Normal; color: entry.tone === 0 ? theme.attention : entry.tone === 3 ? theme.danger : theme.quiet }
            }
            HoverHandler { id: hot; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: { root.current = entry.index; list.forceActiveFocus() } }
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
            Copy { width: parent.width; visible: root.selected !== null; text: root.selected ? root.selected.agent + ", " + root.selected.status.toLowerCase() : ""; elide: Text.ElideRight; font.weight: Font.Medium }
            Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: root.selected ? root.reasons[root.selected.tone] : "" }
        }
        Copy { x: 26; anchors.bottom: parent.bottom; anchors.bottomMargin: 20; text: "No checks recorded"; font.weight: Font.Medium }
    }
    Copy { x: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: root.office ? "Arrow keys to choose, Tab to move" : "↑ ↓ to choose, Tab to move"; font.pixelSize: 13; color: theme.quiet }
    Copy { anchors.right: parent.right; anchors.rightMargin: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: root.notice; font.pixelSize: 13; color: theme.quiet }
}
