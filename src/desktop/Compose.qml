pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property var jobs
    readonly property var state: jobs.state
    readonly property var plan: state.plan ?? ({})
    readonly property bool planned: (plan.jobs ?? []).length > 0
    readonly property int number: plan.number ?? 0
    readonly property bool added: sent && plan.goal === undefined
    property bool sent: false
    property string wish: ""
    property string room: (plan.limits ?? []).join(", ")
    property var drafts: []
    property int chosen: 0
    property bool narrow: room !== ""
    readonly property string example: "Write a welcome note, list the opening hours and add up the prices"
    property int fresh: 0
    property bool fixing: false
    property bool branding: false
    readonly property var clips: state.clips ?? []
    readonly property bool reading: clips.some(clip => clip.busy)
    readonly property bool branded: !!state.brand?.notes || (state.brand?.files ?? []).length > 0
    signal closed
    signal rulesWanted(string project)
    function list(text: string): var {
        return text.split(",").map(part => part.trim()).filter(part => part)
    }
    function take(): void {
        drafts = (plan.jobs ?? []).map(job => ({ title: job.title, goal: job.goal, owner: job.owner, paths: job.paths, expects: job.expects, bug: job.bug, maker: job.maker ?? "", model: job.model ?? "", effort: job.effort ?? "", why: job.why ?? "" }))
        choose(0)
    }
    function choose(index: int): void {
        chosen = Math.max(0, Math.min(drafts.length - 1, index))
        fresh++
    }
    function edit(job: var): void {
        drafts = drafts.map((old, i) => i === chosen ? job : old)
        saver.restart()
    }
    function remove(): void {
        saver.stop()
        if (drafts.length === 1)
            return jobs.dismiss()
        drafts = drafts.filter((_, i) => i !== chosen)
        choose(chosen)
        save()
    }
    function another(): void {
        drafts = drafts.concat([{ title: "", goal: "", owner: state.people[drafts.length % state.people.length], paths: [], expects: [], bug: false }])
        choose(drafts.length - 1)
        save()
    }
    function save(): void {
        saver.stop()
        jobs.amend(drafts, list(room))
    }
    function approve(go: bool): void {
        saver.stop()
        sent = true
        jobs.approve(drafts, list(room), go)
    }
    onPlanChanged: if (plan.goal) wish = plan.goal
    onNumberChanged: { fixing = false; take() }
    onAddedChanged: if (added) closed()
    Component.onCompleted: { wish = plan.goal ?? ""; take() }
    Component.onDestruction: if (saver.running) save()
    Keys.onEscapePressed: closed()
    Theme { id: theme }
    Words { id: words }
    Timer { id: saver; interval: 200; onTriggered: page.save() }
    Copy { objectName: "heading"; x: 40; y: 84; text: page.planned ? "Check the plan." : "Add work."; hero: true }
    Copy { x: 41; y: 136; width: parent.width - 82; elide: Text.ElideRight; text: page.planned && page.plan.thinking ? "Chief is planning again. Your plan stays until the new one is ready." : page.planned ? "" : (page.state.project?.reach ?? 0) >= 2 ? "" : ""; font.pixelSize: 16; color: theme.quiet }
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 40
        y: 84
        spacing: 10
        Pill { objectName: "over"; visible: page.planned && !page.plan.thinking; text: "Start over"; onClicked: page.jobs.dismiss() }
        Pill { objectName: "back"; text: "Back to jobs"; onClicked: page.closed() }
    }
    Loader {
        id: opener
        active: false
        source: "Opener.qml"
        Connections {
            target: opener.item
            ignoreUnknownSignals: true
            function onChosen(files: var) { page.jobs.attach(files); opener.active = false }
            function onDismissed() { opener.active = false }
        }
    }
    DropArea {
        id: drop
        anchors.fill: parent
        enabled: !page.planned && !page.plan.thinking && !page.branding
        onDropped: event => { if (event.hasUrls) { page.jobs.attach(event.urls); event.accept() } }
    }
    Loader {
        enabled: !page.branding
        x: 40
        y: 182
        width: parent.width - 80
        height: parent.height - y - 32
        focus: true
        sourceComponent: page.planned ? proposal : question
        onLoaded: if (page.activeFocus) (item as Item).forceActiveFocus()
    }
    Component {
        id: question
        FocusScope {
            id: ask
            readonly property bool thinking: !!page.plan.thinking
            readonly property bool good: goal.text.trim() !== "" && !page.jobs.busy && !thinking && !page.reading && !!page.state.project?.ruled
            function move(id: string): void {
                page.wish = goal.text
                page.jobs.choose(id)
                goal.write()
            }
            function tell(alone: bool): void {
                if (!good)
                    return
                page.wish = goal.text
                page.room = room.text
                if (alone)
                    page.jobs.sketch(goal.text, page.list(room.text))
                else
                    page.jobs.propose(goal.text, page.list(room.text))
            }
            Scroller {
                objectName: "asking"
                anchors.fill: parent
                contentHeight: wants.height
                Column {
                    id: wants
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: Math.max(0, (ask.height - height) / 3)
                    width: Math.min(620, parent.width)
                    spacing: 12
                    Row {
                        spacing: 14
                        Image { width: 72; height: 72; mipmap: true; source: "art/studio/" + (ask.thinking ? 1 : 2) + ".png" }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 6
                            Copy { title: true; text: ask.thinking ? "Chief is making a plan." : "What do you want done?" }
                            Place { project: page.state.project ?? ({}); projects: page.state.projects ?? []; fixed: ask.thinking; about: ""; onPicked: id => ask.move(id); onMore: page.rulesWanted("") }
                        }
                    }
                    Lines {
                        id: goal
                        objectName: "wish"
                        width: parent.width
                        height: page.clips.length ? 64 : 96
                        focus: true
                        enabled: !ask.thinking
                        sends: true
                        onPasting: event => event.accepted = page.jobs.paste()
                        placeholderText: page.example
                        onSubmitted: ask.tell(false)
                        Rectangle {
                            anchors.fill: parent
                            visible: drop.containsDrag
                            radius: 12
                            color: theme.picked
                            border.width: 2
                            border.color: theme.focusRing
                            Copy { anchors.centerIn: parent; font.weight: Font.Medium; text: "Drop it here to show bots what you mean" }
                        }
                        Component.onCompleted: { text = page.wish; write() }
                    }
                    Clips { objectName: "clips"; width: parent.width; enabled: !ask.thinking; files: page.clips; onRemoved: id => page.jobs.detach(id) }
                    Copy { objectName: "refused"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: page.state.clipped ?? "" }
                    Row {
                        spacing: 18
                        visible: !ask.thinking
                        Link { objectName: "addClip"; text: "Add files"; onClicked: opener.active = true }
                        Link { objectName: "brand"; visible: !!page.state.project?.real; text: "Brand"; onClicked: page.branding = true }
                        Link { objectName: "example"; visible: goal.text === ""; text: "Use this example"; onClicked: { goal.text = page.example; goal.write() } }
                        Link { objectName: "narrow"; visible: !page.narrow; text: "Limit files"; onClicked: { page.narrow = true; room.forceActiveFocus() } }
                    }
                    Field { id: room; objectName: "room"; visible: page.narrow; width: parent.width; enabled: !ask.thinking; placeholderText: "Files or folders, like posts, prices.py"; onAccepted: ask.tell(false); Component.onCompleted: text = page.room }
                    Row {
                        visible: page.state.project?.ruled === false
                        spacing: 10
                        Copy { anchors.verticalCenter: parent.verticalCenter; color: theme.attention; text: "Turn on this project's rules first." }
                        Link { objectName: "ruling"; anchors.verticalCenter: parent.verticalCenter; text: "Open its rules"; onClicked: page.rulesWanted(page.state.project.id) }
                    }
                    Copy { objectName: "hitch"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: theme.attention; text: page.plan.trouble ?? "" }
                    Row {
                        spacing: 10
                        Pill { objectName: "suggest"; primary: true; visible: !ask.thinking; enabled: ask.good; text: "Make a plan"; onClicked: ask.tell(false) }
                        Link { objectName: "single"; anchors.verticalCenter: parent.verticalCenter; leftPadding: 6; visible: ask.good; text: "Write it myself"; onClicked: ask.tell(true) }
                        Pill { objectName: "stop"; visible: ask.thinking; text: "Stop"; onClicked: page.jobs.dismiss() }
                    }
                }
            }
        }
    }
    Component {
        id: proposal
        FocusScope {
            id: review
            readonly property bool again: !!page.plan.thinking
            readonly property int number: page.number
            onNumberChanged: meant.clear()
            function correct(): void {
                if (meant.text.trim() === "" || page.jobs.busy || again)
                    return
                if (saver.running)
                    page.save()
                page.jobs.correct(meant.text)
            }
            readonly property bool good: !again && page.drafts.length > 0 && page.plan.jobs?.length === page.drafts.length && page.plan.jobs.every(job => !job.flaw) && !page.plan.trouble
            Column {
                id: summary
                width: Math.round((parent.width + 80) * 0.42)
                spacing: 6
                Place { project: page.state.project ?? ({}); fixed: true; about: page.drafts.length === 1 ? "gets this job." : "gets these jobs." }
                Copy { objectName: "outcome"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; title: true; font.pixelSize: 19; text: page.plan.outcome ?? "" }
                Link { objectName: "wrong"; visible: !page.plan.own && !page.fixing && !review.again; text: "That's not what I meant"; onClicked: { page.fixing = true; meant.forceActiveFocus() } }
                Column {
                    visible: page.fixing || review.again
                    width: parent.width
                    topPadding: 4
                    spacing: 8
                    Field { id: meant; objectName: "meant"; width: parent.width; enabled: !review.again; maximumLength: 400; placeholderText: "Say what you meant"; Accessible.name: "What you meant"; onAccepted: review.correct() }
                    Copy { objectName: "slip"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: page.plan.slip ? page.plan.slip + " Your plan hasn't changed." : "" }
                    Row {
                        spacing: 8
                        Pill { objectName: "replan"; height: 34; primary: true; visible: !review.again; enabled: meant.text.trim() !== "" && !page.jobs.busy; text: "Plan again"; onClicked: review.correct() }
                        Pill { objectName: "leave"; height: 34; text: review.again ? "Stop" : "Never mind"; onClicked: review.again ? page.jobs.dismiss() : page.fixing = false }
                    }
                }
                Copy { visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: page.plan.bounds ?? "" }
                Copy { visible: (page.plan.left ?? 0) > 0; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: "Chief suggested more than eight jobs, so the last " + page.plan.left + " aren't shown." }
                Item {
                    visible: page.narrow
                    width: parent.width
                    height: 42
                    Copy { id: allowed; y: 14; font.pixelSize: 13; color: theme.quiet; text: "Bots may change" }
                    Field { objectName: "limits"; anchors.left: allowed.right; anchors.leftMargin: 10; anchors.right: parent.right; y: 6; placeholderText: "anything in the project"; Accessible.name: "Files bots may change"; onTextEdited: { page.room = text; saver.restart() } Component.onCompleted: text = page.room }
                }
                Copy { visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: page.plan.trouble ?? "" }
            }
            ListView {
                id: list
                objectName: "drafts"
                y: summary.height + 10
                width: summary.width
                height: choices.y - y - 10
                clip: true
                spacing: 4
                boundsBehavior: Flickable.StopAtBounds
                activeFocusOnTab: true
                focus: true
                enabled: !review.again
                opacity: enabled ? 1 : 0.4
                model: page.drafts.length
                currentIndex: page.chosen
                readonly property var query: (page.plan.asks ?? [])[0] ?? null
                onQueryChanged: Qt.callLater(list.positionViewAtBeginning)
                header: Item {
                    objectName: "query"
                    visible: list.query !== null
                    width: list.width
                    height: visible ? card.height + 8 : 0
                    Rectangle {
                        id: card
                        width: parent.width
                        height: asked.height + 24
                        radius: 14
                        color: theme.attentionTint
                        Column {
                            id: asked
                            x: 14
                            y: 12
                            width: parent.width - 28
                            spacing: 8
                            Copy { width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: list.query?.ask ?? "" }
                            Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: list.query ? "Chief chose \u201c" + list.query.took + "\u201d. Your answer is kept for this project." : "" }
                            Flow {
                                width: parent.width
                                spacing: 6
                                Repeater {
                                    model: list.query?.options ?? []
                                    Pill {
                                        required property int index
                                        required property string modelData
                                        objectName: "option" + index
                                        height: 34
                                        enabled: !page.jobs.busy
                                        text: modelData
                                        onClicked: {
                                            if (saver.running)
                                                page.save()
                                            page.jobs.decide(list.query.ask, modelData)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                footer: Item {
                    width: list.width
                    height: 38
                    Link { objectName: "another"; x: 10; y: 6; leftPadding: 6; rightPadding: 6; visible: page.drafts.length < 8; text: "Add another job"; onClicked: { page.another(); list.positionViewAtEnd() } }
                }
                Keys.onUpPressed: page.choose(page.chosen - 1)
                Keys.onDownPressed: page.choose(page.chosen + 1)
                delegate: Rectangle {
                    id: row
                    required property int index
                    readonly property var draft: page.drafts[index] ?? ({ title: "", owner: "", paths: [] })
                    readonly property var known: page.plan.jobs?.[index] ?? ({ flaw: "", behind: "" })
                    objectName: "draft" + index
                    width: list.width
                    height: 52
                    radius: 14
                    color: page.chosen === index ? theme.picked : hover.hovered ? theme.floor : "transparent"
                    border.width: page.chosen === index && list.activeFocus ? 2 : 0
                    border.color: theme.focusRing
                    Accessible.role: Accessible.ListItem
                    Accessible.name: name.text + ", " + about.text
                    Copy { id: name; x: 16; anchors.bottom: parent.verticalCenter; width: parent.width - 32; elide: Text.ElideRight; font.weight: Font.Medium; text: row.draft.title || "New job" }
                    Copy { id: about; objectName: "about" + row.index; x: 16; anchors.top: parent.verticalCenter; width: parent.width - 32; elide: Text.ElideRight; font.pixelSize: 13; color: row.known.flaw ? theme.attention : theme.quiet; text: row.known.flaw || row.draft.paths.join(", ") + (row.known.behind ? ", takes turns with \"" + row.known.behind + "\"" : "") }
                    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: { page.choose(row.index); list.forceActiveFocus() } }
                }
            }
            Row {
                id: choices
                anchors.bottom: parent.bottom
                spacing: 8
                readonly property string all: page.drafts.length === 1 ? "this job" : page.drafts.length + " jobs"
                Pill { objectName: "recast"; primary: true; visible: !!page.plan.changed && !review.again; enabled: !page.jobs.busy; text: "Plan again"; onClicked: page.jobs.recast() }
                Pill { objectName: "approve"; visible: !page.plan.changed || review.again; primary: !page.fixing; enabled: review.good && !page.jobs.busy; text: "Start " + choices.all; onClicked: page.approve(true) }
                Pill { objectName: "later"; visible: !page.state.flowing && !page.plan.changed; enabled: review.good && !page.jobs.busy; text: "Save for later"; onClicked: page.approve(false) }
            }
            Rectangle {
                anchors.left: summary.right
                anchors.leftMargin: 30
                anchors.right: parent.right
                height: parent.height
                enabled: !review.again
                opacity: enabled ? 1 : 0.4
                radius: 22
                color: theme.panel
                border.color: theme.line
                Scroller {
                    objectName: "editor"
                    x: 24
                    y: 22
                    width: parent.width - 48
                    height: tools.y - y - 10
                    contentHeight: editor.height + rules.height + 14
                    Loader {
                        id: editor
                        readonly property int turn: page.fresh
                        width: parent.width
                        sourceComponent: JobForm { people: page.state.people; hands: page.state.project?.maker ? (page.state.makers ?? []).filter(maker => maker.allowed) : []; models: page.state.project?.maker ? page.state.models ?? [] : []; job: page.drafts[page.chosen] ?? ({}); onEdited: job => page.edit(job) }
                        onTurnChanged: { active = false; active = true }
                    }
                    Copy { id: rules; objectName: "ruled"; y: editor.height + 14; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "Checked against the " + (page.state.project?.name ?? "") + " rules: " + (page.plan.rules ?? []).map(rule => words.rules[rule].toLowerCase()).join(", ") + (page.plan.own ? "." : ". Chief can't change those.") }
                }
                Row {
                    id: tools
                    x: 24
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 20
                    spacing: 8
                    Pill { objectName: "remove"; height: 36; text: "Remove this job"; onClicked: page.remove() }
                }
            }
        }
    }
    Sheet {
        anchors.fill: parent
        shown: page.branding
        source: Brand { jobs: page.jobs; onClosed: page.branding = false }
        onDismissed: page.branding = false
    }
}
