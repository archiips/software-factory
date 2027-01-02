pragma ComponentBehavior: Bound
import QtQuick
import QtQml.Models

FocusScope {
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
    property bool hushed: false
    readonly property Item brief: card
    property var projects: ({})
    property var verdicts: ({})
    property var seats: ({})
    property bool proving: false
    signal seated(var seats)
    signal visited(string project, int rule)
    property var members: []
    property var staff: null
    readonly property bool real: staff !== null
    readonly property string idle: "No bots are working right now."
    signal opened(var bot)
    signal hired
    function wants(task: var): bool {
        return task.wanted ?? task.tone === 0
    }
    function open() {
        if (real && selected)
            opened(selected)
    }
    readonly property var tasks: {
        const groups = new Map()
        for (const task of staff ?? members) {
            if (!groups.has(task.project)) groups.set(task.project, [])
            groups.get(task.project).push(task)
        }
        const ordered = []
        for (const group of groups.values())
            for (const task of group) ordered.push(task)
        return ordered
    }
    property var selection: null
    onSelectedChanged: proving = false
    onVisibleChanged: proving = false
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
    readonly property var reasons: ["Waiting for your answer. This one is only a sample.", "The last event reported work in progress.", "The work finished. Nothing has checked the result yet.", "The session reported a failure. Later completion events were ignored.", "The session stopped before it finished.", "Connection lost while running. The current outcome is unknown."]
    readonly property var selected: tasks[current] ?? null
    readonly property var tally: {
        let counts = [0, 0, 0, 0, 0, 0]
        for (const task of tasks)
            counts[task.tone]++
        return counts
    }
    readonly property int asking: tasks.filter(wants).length
    readonly property string noun: real ? "bot" : "session"
    readonly property string headline: asking === 0 ? "Nothing needs you." : asking === 1 ? "1 " + noun + " needs you." : asking + " " + noun + "s need you."
    readonly property string breakdown: (real ? ["", "Working"] : labels).map((label, i) => tally[i] + " " + label.toLowerCase()).filter((text, i) => i > 0 && tally[i] > 0).join(", ")
    component Standing: QtObject {
        required property int phase
        required property bool connected
        required property int index
        required property int identity
        required property string provider
        required property var model
        readonly property bool decisions: model.decisions ?? false
        readonly property int tone: connected ? phase : 5
        readonly property string agent: provider + " #" + identity
        readonly property var proof: root.verdicts[agent] ?? null
        readonly property string project: proof?.project ?? (root.projects[agent] || "Unassigned")
        readonly property bool settled: proof?.ended ?? false
        readonly property string job: root.jobs[index] ?? "Sample task"
        readonly property string status: root.labels[tone]
        readonly property string reason: tone === 2 && proof ? proof.verdict === 0 ? "The work finished and every required check passed." : "The work finished, but it isn't proven yet." : root.reasons[tone]
        readonly property color accent: theme.shells[Math.max(0, index) % theme.shells.length]
        readonly property string summary: job + ", " + agent + ", " + status + (settled ? ", " + words.verdict(proof) : "")
    }
    function collect() {
        let found = []
        for (let i = 0; i < states.count; ++i)
            if (states.objectAt(i))
                found.push(states.objectAt(i))
        members = found
    }
    readonly property var shown: plain ? finder.shown.filter(wants).concat(finder.shown.filter(task => !wants(task))) : tasks
    function group(task: var): string {
        return plain && wants(task) ? "Needs you" : task.project
    }
    Keys.onReturnPressed: event => {
        event.accepted = real && !timeline
        if (event.accepted)
            open()
    }
    Keys.onPressed: event => {
        if (event.key !== Qt.Key_N || event.modifiers & ~(Qt.ShiftModifier | Qt.KeypadModifier))
            return
        seek()
        event.accepted = true
    }
    readonly property var inspected: shown.includes(selected) ? selected : null
    function pick(at: int) {
        if (shown.length)
            current = tasks.indexOf(shown[Math.max(0, Math.min(shown.length - 1, at))])
    }
    function settle() {
        proving = false
        const home = office ? room : timeline ? line : list
        home.forceActiveFocus()
    }
    function restart() {
        finder.clear()
        current = 0
        room.frame(false)
    }
    function step(by: int) {
        pick(shown.indexOf(selected) + by)
    }
    function seek() {
        const from = shown.indexOf(selected)
        const next = shown.findIndex((task, i) => i > from && wants(task))
        pick(next >= 0 ? next : shown.findIndex(wants))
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
    Words { id: words }
    Timeline {
        id: line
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
        onOpened: root.proving = true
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
        leftGap: root.real ? 16 : rail.width + 16
        rightGap: 12
        topGap: 60
        bottomGap: 118
        use3D: root.use3D
        motion: root.motion
        tasks: root.tasks
        current: root.current
        hinted: list.pointed
        seats: root.seats
        onSeated: seats => root.seated(seats)
        focus: root.office
        onChosen: index => root.current = index
    }
    Copy { visible: !root.office; x: 40; y: 84; text: root.headline; hero: true }
    Copy { visible: !root.office; x: 41; y: 136; text: root.breakdown; font.pixelSize: 16; color: theme.quiet }
    Pill {
        objectName: "replay"
        visible: !root.office && !root.real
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
        objectName: "controls"
        visible: root.office && !vacant.visible
        anchors.right: parent.right
        anchors.rightMargin: 98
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
            visible: !root.real
            enabled: !root.busy
            text: "Replay sample"
            drawing: "M4 10a6 6 0 1 0 2-4.5 M6 2.5v3.2h3.2"
            onClicked: root.requested()
        }
    }
    Rectangle {
        id: rail
        visible: root.office && !root.real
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
        id: card
        visible: root.office && !vacant.visible
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.bottom: parent.bottom
        readonly property bool tight: root.width < 1150
        anchors.bottomMargin: tight ? 84 : 16
        width: 316
        height: brief.height + 26
        radius: 18
        color: theme.panel
        opacity: 0.96
        border.color: theme.line
        Column {
            id: brief
            objectName: "brief"
            x: 16
            y: 13
            width: parent.width - 32
            spacing: 3
            Copy { width: parent.width; elide: Text.ElideRight; font.pixelSize: 15; font.weight: Font.DemiBold; text: root.selected?.job ?? (root.real ? root.idle : root.notice) }
            Copy { visible: root.selected !== null; width: parent.width; elide: Text.ElideRight; font.pixelSize: 13; font.weight: Font.Medium; color: root.selected?.tone === 0 ? theme.attention : root.selected?.tone === 3 ? theme.danger : theme.quiet; text: root.selected ? root.selected.status + ", " + root.selected.agent : "" }
            Copy { visible: root.selected !== null && (root.real || !card.tight); width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; text: root.selected ? root.selected.reason : "" }
            Facts { width: parent.width; topPadding: 4; full: false; task: root.selected; onOpened: root.proving = true }
            Item { visible: root.real; width: 1; height: 6 }
            Pill { objectName: "openBot"; visible: root.real; primary: root.selected !== null && root.wants(root.selected); text: "Look"; onClicked: root.open() }
        }
    }
    Column {
        id: vacant
        objectName: "vacant"
        visible: root.office && root.real && root.tasks.length === 0
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -24
        spacing: 14
        Image { anchors.horizontalCenter: parent.horizontalCenter; width: 150; height: 150; mipmap: true; source: "art/studio/4.png" }
        Copy { anchors.horizontalCenter: parent.horizontalCenter; title: true; font.pixelSize: 26; text: root.idle }
        Pill { objectName: "hire"; anchors.horizontalCenter: parent.horizontalCenter; primary: true; text: "Add work"; onClicked: root.hired() }
    }
    Finder {
        id: finder
        objectName: "finder"
        noun: root.noun
        visible: root.plain
        x: 38
        y: 176
        width: parent.width - 78
        tasks: root.tasks
        onChanged: if (!shown.includes(root.selected)) root.pick(0)
        onDismissed: list.forceActiveFocus()
    }
    Shortcut {
        sequences: [StandardKey.Find]
        enabled: root.visible && root.plain && !root.hushed
        onActivated: finder.search()
    }
    ListView {
        id: list
        visible: root.plain || root.office && !root.real
        objectName: "roster"
        property int pointed: -1
        x: root.office ? 16 : 28
        y: root.office ? 106 : 226
        width: root.office ? rail.width - 8 : Math.round(parent.width * 0.58)
        height: root.office ? rail.height - 54 : root.height - y - 92
        model: root.shown
        currentIndex: root.shown.indexOf(root.selected)
        keyNavigationEnabled: false
        Keys.onUpPressed: root.step(-1)
        Keys.onDownPressed: root.step(1)
        Keys.onLeftPressed: finder.cycle(-1)
        Keys.onRightPressed: finder.cycle(1)
        Keys.onEscapePressed: finder.clear()
        Keys.onPressed: event => {
            if (event.modifiers & ~(Qt.ShiftModifier | Qt.KeypadModifier))
                return
            if (event.key === Qt.Key_Home)
                root.pick(0)
            else if (event.key === Qt.Key_End)
                root.pick(root.shown.length - 1)
            else if (event.key === Qt.Key_Slash)
                finder.search()
            else
                return
            event.accepted = true
        }
        focus: root.plain
        activeFocusOnTab: root.plain
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        delegate: Item {
            id: slot
            required property int index
            required property var modelData
            readonly property string section: root.group(modelData)
            readonly property bool first: index === 0 || !root.shown[index - 1] || root.group(root.shown[index - 1]) !== section
            readonly property int lead: !first ? 0 : root.slim ? 13 : 24
            width: list.width
            height: lead + entry.height
            Copy {
                objectName: "heading"
                readonly property string section: slot.section
                visible: slot.first && !root.slim
                height: slot.lead
                width: parent.width
                leftPadding: 10
                text: section + "   " + root.shown.filter(task => root.group(task) === section).length
                font.weight: Font.DemiBold
                font.pixelSize: 12
                color: theme.quiet
                elide: Text.ElideRight
            }
            Rectangle { visible: slot.first && root.slim && slot.index > 0; x: (parent.width - width) / 2; y: 6; width: 22; height: 1; color: theme.line }
            Rectangle {
                id: entry
                readonly property int index: slot.index
                readonly property var modelData: slot.modelData
                y: slot.lead
                readonly property int tone: modelData.tone
                readonly property bool current: root.selected === modelData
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
                Copy { visible: !root.slim; x: 54; width: parent.width - 62; elide: Text.ElideRight; anchors.top: parent.verticalCenter; anchors.topMargin: 1; text: root.office ? entry.modelData.status + ", " + entry.modelData.agent : (entry.tone === 0 ? entry.modelData.project + ", " : "") + entry.modelData.agent + (entry.modelData.settled ? ", " + words.verdicts[entry.modelData.proof.verdict].toLowerCase() : ""); font.pixelSize: 13; color: theme.quiet }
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
                TapHandler { onTapped: { root.pick(entry.index); if (root.office) room.forceActiveFocus(); else list.forceActiveFocus() } }
            }
        }
    }
    Rectangle {
        id: details
        objectName: "details"
        readonly property bool compact: height < 480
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
            readonly property bool raised: root.inspected?.tone === 0
            visible: root.inspected !== null
            x: details.compact ? 18 : (parent.width - width) / 2
            y: details.compact ? 10 : 14
            height: details.compact ? 54 : details.height * 0.34
            width: height
            mipmap: true
            source: "art/studio/" + (root.inspected?.tone ?? 4) + ".png"
        }
        Column {
            visible: root.inspected !== null
            x: 26
            y: details.compact ? 24 : figure.y + figure.height + 10
            width: parent.width - 52
            spacing: details.compact ? 1 : 5
            Copy { x: details.compact ? 54 : 0; width: parent.width - x; bottomPadding: details.compact ? 14 : 0; title: true; font.pixelSize: details.compact ? 18 : 23; text: root.inspected?.job ?? ""; elide: Text.ElideRight }
            Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: details.compact ? 13 : 14; color: theme.quiet; text: root.inspected ? root.inspected.reason : "" }
            Item { width: 1; height: 5 }
            Facts { width: parent.width; spacing: details.compact ? 1 : 5; task: root.inspected; onOpened: root.proving = true }
            Item { visible: root.real; width: 1; height: 8 }
            Pill { objectName: "openListed"; visible: root.real; primary: root.inspected !== null && root.wants(root.inspected); text: "Look"; onClicked: root.open() }
        }
        Column {
            objectName: "nothing"
            visible: root.inspected === null
            anchors.centerIn: parent
            width: parent.width - 52
            spacing: 14
            Copy { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; text: root.tasks.length === 0 ? (root.real ? root.idle : root.notice) : root.shown.length === 0 ? "No " + root.noun + "s match these filters." : "Choose a " + root.noun + " to see its details." }
            Pill { objectName: "reset"; anchors.horizontalCenter: parent.horizontalCenter; visible: finder.narrowed; text: "Clear filters"; onClicked: { finder.clear(); list.forceActiveFocus() } }
        }
    }
    Copy { x: root.office ? 24 : 40; visible: !root.office || room.rendered && !room.explored && !vacant.visible; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: root.office ? "Drag to look around, scroll to zoom" : root.timeline ? "↑ ↓ sessions, ← → events" : root.width < 1000 ? "/ search, N next" : "↑ ↓ choose, ← → project, N next, / search"; font.pixelSize: 13; color: theme.quiet }
    Copy { anchors.right: parent.right; anchors.rightMargin: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; visible: !root.office && !root.real; text: root.notice; font.pixelSize: 13; color: theme.quiet }
    Sheet {
        objectName: "proofSheet"
        anchors.fill: parent
        shown: root.proving && root.selected?.proof !== null
        onDismissed: root.settle()
        source: Proof {
            task: root.selected
            onClosed: root.settle()
            onVisited: (project, rule) => { root.proving = false; root.visited(project, rule) }
        }
    }
}
