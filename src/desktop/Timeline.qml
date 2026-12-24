pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

FocusScope {
    id: view
    required property var tasks
    required property int current
    property var moments: []
    property int marked: -1
    signal chosen(int index)
    signal opened
    readonly property int margin: width < 1100 ? 232 : 272
    readonly property int tail: 176
    readonly property real pitch: Math.max(34, Math.min(64, (lanes.width - margin - tail) / Math.max(1, moments.length)))
    readonly property bool scrolls: lanes.contentWidth > lanes.width + 1
    readonly property var stories: {
        const found = tasks.map(() => [])
        const places = new Map(tasks.map((task, i) => [task.agent, i]))
        moments.forEach((moment, step) => found[places.get(moment.agent)]?.push({step, kind: moment.kind, outcome: moment.outcome, tone: tones[moment.kind], counted: moment.outcome < 2, text: describe(moment)}))
        return found
    }
    readonly property var story: stories[current] ?? []
    readonly property var tones: [1, 0, 2, 3, 4, 5]
    readonly property var marks: ["M8 6l6 4l-6 4z", "M10 5.2v5.6 M10 14.2v0.1", "M7.2 15v-9.5h6.2l-1.4 2.7l1.4 2.7h-6.2", "M7 7l6 6 M13 7l-6 6", "M7.2 7.2h5.6v5.6h-5.6z", "M6 10h2.4 M11.6 10h2.4"]
    readonly property var acts: ["Started work", "Asked for your decision", "Said it was finished", "Reported a failure", "Stopped before finishing", "Lost its connection"]
    readonly property var endings: ["Waiting for you", "Running", "Finished, not checked", "Failed", "Stopped", "Connection lost"]
    function describe(moment: var): string {
        const act = acts[moment.kind]
        return [act, "Messages went missing, so the connection was dropped", act + " again. Repeat ignored.", act + ". Arrived late and was ignored.", act + ". Ignored because the session had already ended.", act + ". Ignored because the session is unknown."][moment.outcome]
    }
    function choose(index: int, step: int) {
        if (index >= 0 && index < tasks.length && index !== current)
            chosen(index)
        marked = step
        reveal()
    }
    function walk(by: int) {
        if (!story.length)
            return
        const at = story.findIndex(s => s.step === marked)
        marked = story[at < 0 ? (by > 0 ? 0 : story.length - 1) : Math.max(0, Math.min(story.length - 1, at + by))].step
        reveal()
    }
    function reveal() {
        lanes.positionViewAtIndex(current, ListView.Contain)
        if (marked < 0)
            return
        showMarked()
        Qt.callLater(showMarked)
        const x = marked * pitch
        const room = lanes.width - margin
        lanes.contentX = Math.max(0, Math.min(lanes.contentWidth - lanes.width, Math.max(x + pitch - room, Math.min(lanes.contentX, x))))
    }
    function showMarked() {
        const at = story.findIndex(s => s.step === marked)
        if (at < 0)
            return
        log.forceLayout()
        log.positionViewAtIndex(at, ListView.Contain)
    }
    onMomentsChanged: marked = -1
    Accessible.role: Accessible.Pane
    Accessible.name: "Timeline"
    Theme { id: theme }
    ListView {
        id: lanes
        objectName: "lanes"
        x: 28
        width: panel.x - x - 20
        height: parent.height
        model: view.tasks
        currentIndex: view.current
        contentWidth: Math.max(width, view.margin + view.moments.length * view.pitch + view.tail)
        flickableDirection: Flickable.AutoFlickIfNeeded
        boundsBehavior: Flickable.StopAtBounds
        keyNavigationEnabled: false
        clip: true
        focus: true
        activeFocusOnTab: true
        Keys.onUpPressed: view.choose(Math.max(0, view.current - 1), -1)
        Keys.onDownPressed: view.choose(Math.min(view.tasks.length - 1, view.current + 1), -1)
        Keys.onLeftPressed: view.walk(-1)
        Keys.onRightPressed: view.walk(1)
        delegate: Item {
            id: slot
            required property int index
            required property var modelData
            readonly property string section: modelData.project
            readonly property bool first: view.tasks[index - 1]?.project !== section
            readonly property int lead: first ? 26 : 0
            width: lanes.contentWidth
            height: lead + lane.height
            Copy {
                objectName: "heading"
                readonly property string section: slot.section
                visible: slot.first
                x: lanes.contentX
                height: slot.lead
                leftPadding: 10
                text: section + "   " + view.tasks.filter(task => task.project === section).length
                font.weight: Font.DemiBold
                font.pixelSize: 12
                color: theme.quiet
            }
            Item {
                id: lane
                readonly property int index: slot.index
                readonly property var modelData: slot.modelData
                y: slot.lead
                readonly property bool current: view.current === index
                readonly property var story: view.stories[index] ?? []
                readonly property var counted: story.filter(s => s.counted)
                readonly property bool open: modelData.tone < 2
                readonly property real last: view.moments.length * view.pitch
                readonly property real finish: open || !story.length ? last : (story[story.length - 1].step + 0.5) * view.pitch
                objectName: "lane" + index
                width: lanes.contentWidth
                height: 62
                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.summary + ". " + story.map(s => s.text).join(", ")
                Accessible.selected: current
                Rectangle {
                    x: lanes.contentX
                    width: lanes.width
                    height: parent.height - 4
                    radius: 14
                    color: lane.current ? theme.panel : hot.hovered ? theme.floor : "transparent"
                    border.width: lane.current && lanes.activeFocus ? 2 : 1
                    border.color: lane.current ? (lanes.activeFocus ? theme.focusRing : theme.line) : "transparent"
                }
                HoverHandler { id: hot; cursorShape: Qt.PointingHandCursor }
                TapHandler {
                    onTapped: {
                        view.choose(lane.index, -1)
                        lanes.forceActiveFocus()
                    }
                }
                Item {
                    x: lanes.contentX + view.margin
                    width: lanes.width - view.margin - 2
                    height: parent.height - 4
                    clip: true
                    Item {
                        x: -lanes.contentX
                        height: parent.height
                        Repeater {
                            model: lane.counted
                            Rectangle {
                                id: stretch
                                required property int index
                                required property var modelData
                                readonly property real from: (modelData.step + 0.5) * view.pitch
                                readonly property real to: index + 1 < lane.counted.length ? (lane.counted[index + 1].step + 0.5) * view.pitch : lane.open ? lane.last : from
                                readonly property bool waiting: modelData.tone === 0 && modelData.outcome === 0
                                objectName: "stretch" + modelData.step
                                x: from
                                width: to - from
                                height: waiting ? 14 : 8
                                radius: height / 2
                                anchors.verticalCenter: parent.verticalCenter
                                color: Qt.alpha(theme.shells[modelData.tone], waiting ? 0.75 : 0.42)
                            }
                        }
                        Row {
                            visible: !lane.open && lane.counted.length > 0 && lane.story.length > lane.counted.length && lane.finish > x + 8
                            x: lane.counted.length ? (lane.counted[lane.counted.length - 1].step + 0.5) * view.pitch + 16 : 0
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 5
                            Repeater {
                                model: Math.max(0, Math.floor((lane.finish - parent.x - 12) / 8))
                                Rectangle { width: 3; height: 3; radius: 1.5; color: theme.line }
                            }
                        }
                        Repeater {
                            model: lane.story
                            Rectangle {
                                id: node
                                required property var modelData
                                readonly property bool counted: modelData.counted
                                readonly property bool marked: view.marked === modelData.step
                                readonly property int tone: modelData.outcome === 1 ? 5 : modelData.tone
                                objectName: "event" + modelData.step
                                x: (modelData.step + 0.5) * view.pitch - width / 2
                                anchors.verticalCenter: parent.verticalCenter
                                width: counted ? 26 : 16
                                height: width
                                radius: width / 2
                                color: counted ? theme.shells[tone] : lane.current ? theme.panel : theme.page
                                border.width: marked ? 3 : 2
                                border.color: marked ? theme.focusRing : counted ? (lane.current ? theme.panel : theme.page) : theme.quiet
                                Accessible.role: Accessible.Button
                                Accessible.name: (modelData.step + 1) + ". " + modelData.text
                                Accessible.onPressAction: view.choose(lane.index, modelData.step)
                                Shape {
                                    visible: node.counted
                                    anchors.centerIn: parent
                                    width: 20
                                    height: 20
                                    preferredRendererType: Shape.CurveRenderer
                                    ShapePath {
                                        strokeColor: "#1c2028"
                                        fillColor: "transparent"
                                        strokeWidth: 1.9
                                        capStyle: ShapePath.RoundCap
                                        joinStyle: ShapePath.RoundJoin
                                        PathSvg { path: view.marks[node.tone === 5 ? 5 : node.modelData.kind] }
                                    }
                                }
                                HoverHandler { cursorShape: Qt.PointingHandCursor }
                                TapHandler {
                                    gesturePolicy: TapHandler.WithinBounds
                                    onTapped: {
                                        view.choose(lane.index, node.modelData.step)
                                        lanes.forceActiveFocus()
                                    }
                                }
                            }
                        }
                        Copy {
                            objectName: "ending"
                            x: lane.finish + (lane.open ? 12 : 22)
                            anchors.verticalCenter: parent.verticalCenter
                            text: lane.story.length ? lane.modelData.tone === 2 && lane.modelData.proof ? lane.modelData.proof.verdict === 0 ? "Finished, verified" : "Finished, not proven" : view.endings[lane.modelData.tone] : "Nothing recorded yet"
                            font.pixelSize: 13
                            font.weight: lane.modelData.tone === 0 || lane.modelData.tone === 3 ? Font.Medium : Font.Normal
                            color: lane.modelData.tone === 0 ? theme.attention : lane.modelData.tone === 3 ? theme.danger : theme.quiet
                        }
                    }
                }
                Image { x: lanes.contentX + 6; y: 7; width: 44; height: 44; mipmap: true; source: "art/studio/" + lane.modelData.tone + ".png" }
                Copy { x: lanes.contentX + 58; y: 10; width: view.margin - 70; elide: Text.ElideRight; text: lane.modelData.job; font.pixelSize: 15; font.weight: Font.Medium }
                Copy { x: lanes.contentX + 58; y: 31; width: view.margin - 70; elide: Text.ElideRight; objectName: "caption"; text: lane.modelData.agent + (view.scrolls ? ", " + lane.modelData.status.toLowerCase() : ""); font.pixelSize: 13; color: view.scrolls && lane.modelData.tone === 0 ? theme.attention : theme.quiet }
            }
        }
    }
    Rectangle {
        id: panel
        anchors.right: parent.right
        anchors.rightMargin: 40
        width: Math.max(250, Math.min(320, parent.width * 0.26))
        height: parent.height
        radius: 22
        color: theme.panel
        border.color: theme.line
        clip: true
        Image { id: face; x: 16; y: 14; width: 64; height: 64; mipmap: true; visible: view.tasks.length > 0; source: "art/studio/" + (view.tasks[view.current]?.tone ?? 4) + ".png" }
        Copy { x: 86; y: 24; width: parent.width - 104; elide: Text.ElideRight; font.pixelSize: 17; title: true; text: view.tasks[view.current]?.job ?? "Nothing recorded" }
        Copy { x: 86; y: 49; width: parent.width - 104; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: view.tasks.length ? (view.tasks[view.current]?.agent ?? "") + ", " + (view.tasks[view.current]?.status ?? "").toLowerCase() : "" }
        ListView {
            id: log
            objectName: "story"
            x: 12
            y: 92
            width: parent.width - 24
            height: scope.y - y - 20
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: view.story
            delegate: Rectangle {
                id: line
                required property var modelData
                width: ListView.view.width
                height: words.implicitHeight + 16
                radius: 10
                color: view.marked === modelData.step ? theme.picked : over.hovered ? theme.floor : "transparent"
                Accessible.role: Accessible.ListItem
                Accessible.name: words.text
                Copy { x: 6; y: 8; width: 22; horizontalAlignment: Text.AlignRight; font.pixelSize: 13; color: theme.quiet; text: line.modelData.step + 1 }
                Copy { id: words; x: 40; y: 8; width: parent.width - 48; wrapMode: Text.WordWrap; font.pixelSize: 13; font.weight: line.modelData.counted ? Font.Medium : Font.Normal; color: line.modelData.counted ? theme.ink : theme.quiet; text: line.modelData.text }
                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: { view.choose(view.current, line.modelData.step); lanes.forceActiveFocus() } }
            }
        }
        Rectangle { x: 18; width: parent.width - 36; height: 1; anchors.bottom: scope.top; anchors.bottomMargin: 10; color: theme.line }
        Facts { id: scope; x: 22; width: parent.width - 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 14; full: false; task: view.tasks[view.current] ?? null; onOpened: view.opened() }
    }
}
