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
    property bool use3D: false
    property bool wide: false
    readonly property bool slim: office && !wide
    property bool motion: !Qt.application.arguments.includes("--reduce-motion")
    property var projects: ({})
    property var members: []
    readonly property var tasks: {
        const groups = new Map()
        for (const task of members) {
            if (!groups.has(task.project)) groups.set(task.project, [])
            groups.get(task.project).push(task)
        }
        const ordered = []
        for (const group of groups.values())
            for (const task of group) ordered.push(task)
        return ordered
    }
    property var selection: null
    onCurrentChanged: selection = tasks[current] ?? null
    onTasksChanged: {
        const retained = tasks.indexOf(selection)
        current = retained >= 0 ? retained : Math.max(0, Math.min(current, tasks.length - 1))
        selection = tasks[current] ?? null
    }
    property bool timeline: false
    readonly property bool plain: !office && !timeline
    property var events: null
    property var moments: []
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
        readonly property string project: root.projects[agent] || "Unassigned"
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
        members = found
    }
    function step(by: int) {
        current = Math.max(0, Math.min(tasks.length - 1, current + by))
    }
    component Record: QtObject {
        required property string provider
        required property int identity
        required property int kind
        required property int outcome
        readonly property string agent: provider + " #" + identity
    }
    function gather() {
        moments = Array.from({length: past.count}, (_, i) => past.objectAt(i)).filter(entry => entry)
    }
    Instantiator {
        id: past
        model: root.events
        delegate: Record {}
        onObjectAdded: Qt.callLater(root.gather)
        onObjectRemoved: Qt.callLater(root.gather)
    }
    Theme { id: theme }
    Timeline {
        objectName: "timeline"
        visible: root.timeline
        focus: root.timeline
        y: 182
        width: parent.width
        height: parent.height - y - 92
        tasks: root.tasks
        current: root.current
        moments: root.moments
        onChosen: index => root.current = index
    }
    Instantiator {
        id: states
        model: root.sessions
        delegate: Standing {}
        onObjectAdded: Qt.callLater(root.collect)
        onObjectRemoved: Qt.callLater(root.collect)
        onCountChanged: root.collect()
    }
    Room {
        id: room
        objectName: "room"
        anchors.fill: parent
        visible: root.office
        leftGap: rail.width + 16
        rightGap: 12
        topGap: 60
        bottomGap: 118
        use3D: root.use3D
        motion: root.motion
        tasks: root.tasks
        current: root.current
        hinted: list.pointed
        focus: root.office
        onChosen: index => root.current = index
    }
    Copy { visible: !root.office; x: 40; y: 84; text: root.headline; hero: true }
    Copy { visible: !root.office; x: 41; y: 136; text: root.breakdown; font.pixelSize: 16; color: theme.quiet }
    Pill {
        objectName: "replay"
        visible: !root.office
        anchors.right: parent.right
        anchors.rightMargin: 40
        y: 92
        enabled: !root.busy
        text: root.busy ? "Loading…" : "Replay sample"
        onClicked: root.requested()
    }
    Rectangle {
        id: fade
        readonly property color haze: theme.dark ? "#14161d" : "#fbfbfa"
        visible: room.rendered && room.camera.zoom > 1
        width: parent.width
        height: 64
        gradient: Gradient {
            GradientStop { position: 0; color: fade.haze }
            GradientStop { position: 0.5; color: Qt.alpha(fade.haze, 0.86) }
            GradientStop { position: 1; color: Qt.alpha(fade.haze, 0) }
        }
    }
    Row {
        visible: root.office
        anchors.right: parent.right
        anchors.rightMargin: 60
        y: 14
        spacing: 2
        Glyph {
            objectName: "angle"
            visible: room.rendered
            text: room.low ? "Overview" : "Floor view"
            drawing: room.low ? "M10 4.5l7.5 5.5l-7.5 5.5l-7.5-5.5z" : "M2.5 8.5h15 M7 8.5l-4 7 M13 8.5l4 7 M10 8.5v7"
            onClicked: room.frame(!room.low)
        }
        Glyph {
            objectName: "fit"
            text: "Fit everyone"
            drawing: "M3 7V5a2 2 0 0 1 2-2h2 M13 3h2a2 2 0 0 1 2 2v2 M17 13v2a2 2 0 0 1-2 2h-2 M7 17H5a2 2 0 0 1-2-2v-2"
            onClicked: room.frame(room.low)
        }
        Glyph {
            objectName: "motion"
            visible: room.rendered
            solid: true
            text: root.motion ? "Pause motion" : "Resume motion"
            drawing: root.motion ? "M5.5 4h3v12h-3z M11.5 4h3v12h-3z" : "M6 3.5L16 10L6 16.5z"
            onClicked: root.motion = !root.motion
        }
        Glyph {
            enabled: !root.busy
            text: "Replay sample"
            drawing: "M4 10a6 6 0 1 0 2-4.5 M6 2.5v3.2h3.2"
            onClicked: root.requested()
        }
    }
    Rectangle {
        id: rail
        visible: root.office
        x: 12
        y: 60
        width: root.wide ? 252 : 60
        Behavior on width { enabled: root.motion; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
        height: Math.min(list.contentHeight + 54, root.height - y - 84)
        radius: 20
        color: theme.panel
        opacity: 0.94
        border.color: theme.line
        Glyph {
            objectName: "sessions"
            x: 12
            y: 8
            text: root.wide ? "Hide sessions" : "Show sessions"
            drawing: "M4.5 3.5h11a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2h-11a2 2 0 0 1-2-2v-9a2 2 0 0 1 2-2z M8 3.5v13"
            onClicked: root.wide = !root.wide
        }
        Copy { visible: root.wide; x: 56; y: 17; text: "Sessions"; font.weight: Font.DemiBold }
        Copy { visible: root.wide; anchors.right: parent.right; anchors.rightMargin: 18; y: 17; text: root.tasks.length; color: theme.quiet }
    }
    Rectangle {
        visible: root.office
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        width: 292
        height: brief.height + 26
        radius: 18
        color: theme.panel
        opacity: 0.96
        border.color: theme.line
        Column {
            id: brief
            x: 16
            y: 13
            width: parent.width - 32
            spacing: 3
            Copy { width: parent.width; elide: Text.ElideRight; font.pixelSize: 15; font.weight: Font.DemiBold; text: root.selected?.job ?? root.notice }
            Copy { visible: root.selected !== null; width: parent.width; elide: Text.ElideRight; font.pixelSize: 13; font.weight: Font.Medium; color: root.selected?.tone === 0 ? theme.attention : root.selected?.tone === 3 ? theme.danger : theme.quiet; text: root.selected ? root.selected.status + ", " + root.selected.agent : "" }
            Copy { visible: root.selected !== null; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; text: root.selected ? root.reasons[root.selected.tone] : "" }
            Copy { color: theme.quiet; font.pixelSize: 12; text: "No checks recorded" }
        }
    }
    ListView {
        id: list
        visible: !root.timeline
        objectName: "roster"
        property int pointed: -1
        x: root.office ? 16 : 28
        y: root.office ? 106 : 182
        width: root.office ? rail.width - 8 : Math.round(parent.width * 0.56)
        height: root.office ? rail.height - 54 : root.height - y - 92
        model: root.tasks
        section.property: "project"
        section.delegate: Copy {
            required property string section
            height: root.slim ? 13 : 24
            width: list.width
            leftPadding: 10
            text: root.slim ? "" : section + "   " + root.tasks.filter(task => task.project === section).length
            font.weight: Font.DemiBold
            font.pixelSize: 12
            color: theme.quiet
            elide: Text.ElideRight
            Rectangle { visible: root.slim && parent.y > 0; anchors.centerIn: parent; width: 22; height: 1; color: theme.line }
        }
        currentIndex: root.current
        keyNavigationEnabled: false
        Keys.onUpPressed: root.step(-1)
        Keys.onDownPressed: root.step(1)
        focus: root.plain
        activeFocusOnTab: root.plain
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        delegate: Rectangle {
            id: entry
            required property int index
            required property var modelData
            readonly property int tone: modelData.tone
            readonly property bool current: root.current === index
            width: list.width
            height: root.slim ? 50 : root.office ? 56 : 66
            radius: 14
            color: current ? (root.office ? theme.picked : theme.panel) : hot.hovered ? theme.floor : "transparent"
            border.width: current && list.activeFocus ? 2 : 1
            border.color: current && !root.office ? (list.activeFocus ? theme.focusRing : theme.line) : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.summary
            Accessible.selected: current
            Image { x: 4; anchors.verticalCenter: parent.verticalCenter; width: 44; height: 44; mipmap: true; source: "art/studio/" + entry.tone + ".png" }
            Rectangle { visible: root.slim && entry.tone === 0; x: 36; y: 6; width: 11; height: 11; radius: 5.5; color: "#f0a13a"; border.width: 2; border.color: theme.panel }
            Copy { visible: !root.slim; x: 54; width: parent.width - 62; elide: Text.ElideRight; anchors.bottom: parent.verticalCenter; text: entry.modelData.job; font.pixelSize: 15; font.weight: Font.Medium }
            Copy { visible: !root.slim; x: 54; width: parent.width - 62; elide: Text.ElideRight; anchors.top: parent.verticalCenter; anchors.topMargin: 1; text: root.office ? entry.modelData.status + ", " + entry.modelData.agent : entry.modelData.agent; font.pixelSize: 13; color: theme.quiet }
            Rectangle {
                anchors.right: parent.right
                visible: !root.office
                anchors.rightMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                width: status.implicitWidth + 24
                height: 28
                radius: 14
                color: entry.tone === 0 ? theme.attentionTint : "transparent"
                Copy { id: status; anchors.centerIn: parent; text: entry.modelData.status; font.pixelSize: 13; font.weight: entry.tone === 0 || entry.tone === 3 ? Font.Medium : Font.Normal; color: entry.tone === 0 ? theme.attention : entry.tone === 3 ? theme.danger : theme.quiet }
            }
            HoverHandler { id: hot; cursorShape: Qt.PointingHandCursor; onHoveredChanged: if (hovered) list.pointed = entry.index; else if (list.pointed === entry.index) list.pointed = -1 }
            TapHandler { onTapped: { root.current = entry.index; if (root.office) room.forceActiveFocus(); else list.forceActiveFocus() } }
        }
    }
    Rectangle {
        id: details
        visible: root.plain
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
        Image {
            id: figure
            objectName: "figure"
            readonly property bool raised: root.selected?.tone === 0
            anchors.horizontalCenter: parent.horizontalCenter
            y: 18
            height: Math.max(96, details.height * 0.42)
            width: height
            mipmap: true
            source: "art/studio/" + (root.selected?.tone ?? 4) + ".png"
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
    Copy { x: root.office ? 24 : 40; visible: !root.office || room.rendered && !room.explored; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: root.office ? "Drag to look around, scroll to zoom" : root.timeline ? "↑ ↓ sessions, ← → events" : "↑ ↓ to choose, Tab to move"; font.pixelSize: 13; color: theme.quiet }
    Copy { visible: !root.office; anchors.right: parent.right; anchors.rightMargin: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: root.notice; font.pixelSize: 13; color: theme.quiet }
}
