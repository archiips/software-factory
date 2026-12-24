pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property var jobs
    readonly property var state: jobs.state
    readonly property var plan: state.plan ?? ({})
    readonly property var update: state.update ?? ({})
    readonly property bool planned: (plan.jobs ?? []).length > 0
    readonly property bool live: (state.jobs ?? []).some(job => job.ending < 5)
    readonly property int number: plan.number ?? 0
    readonly property bool added: sent && plan.goal === undefined
    property bool sent: false
    property string wish: plan.goal ?? ""
    property string room: (plan.limits ?? []).join(", ")
    property var drafts: []
    property int chosen: 0
    property int fresh: 0
    signal closed
    signal visited(int job)
    function list(text: string): var {
        return text.split(",").map(part => part.trim()).filter(part => part)
    }
    function take(): void {
        drafts = (plan.jobs ?? []).map(job => ({ title: job.title, goal: job.goal, owner: job.owner, paths: job.paths, expects: job.expects, bug: job.bug }))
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
    function approve(): void {
        saver.stop()
        sent = true
        jobs.approve(drafts, list(room))
    }
    onNumberChanged: take()
    onAddedChanged: if (added) closed()
    Component.onCompleted: take()
    Component.onDestruction: if (saver.running) save()
    Keys.onEscapePressed: closed()
    Theme { id: theme }
    Words { id: words }
    Timer { id: saver; interval: 200; onTriggered: page.save() }
    Copy { x: 40; y: 84; text: "Ask Chief."; hero: true }
    Copy { x: 41; y: 136; width: parent.width - 82; elide: Text.ElideRight; text: "Chief is a pretend agent for now. It splits what you write at commas and \"and\"."; font.pixelSize: 16; color: theme.quiet }
    Pill { objectName: "back"; anchors.right: parent.right; anchors.rightMargin: 40; y: 84; text: "Back to jobs"; onClicked: page.closed() }
    Loader {
        x: 40
        y: 182
        width: parent.width - 80
        height: parent.height - y - 92
        focus: true
        sourceComponent: page.planned ? proposal : question
        onLoaded: if (page.activeFocus) (item as Item).forceActiveFocus()
    }
    Component {
        id: question
        FocusScope {
            id: ask
            readonly property real half: page.live ? (width - 30) / 2 : Math.min(620, width)
            Column {
                id: wants
                x: page.live ? 0 : (parent.width - width) / 2
                width: ask.half
                spacing: 12
                Row {
                    spacing: 14
                    Image { width: 84; height: 84; mipmap: true; source: "art/studio/" + (page.plan.thinking ? 1 : 2) + ".png" }
                    Copy { anchors.verticalCenter: parent.verticalCenter; width: wants.width - 98; wrapMode: Text.WordWrap; title: true; text: page.plan.thinking ? "Chief is splitting it up." : "What do you want done?" }
                }
                Lines {
                    id: goal
                    objectName: "wish"
                    width: parent.width
                    height: 96
                    focus: true
                    enabled: !page.plan.thinking
                    sends: true
                    placeholderText: "Write a welcome note and list the opening hours"
                    onSubmitted: go.clicked()
                    Component.onCompleted: { text = page.wish; write() }
                }
                Field { id: room; objectName: "room"; width: parent.width; enabled: !page.plan.thinking; placeholderText: "Files or folders bots may change (optional)"; onAccepted: go.clicked(); Component.onCompleted: text = page.room }
                Copy { objectName: "hitch"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: theme.attention; text: page.plan.trouble ?? "" }
                Row {
                    spacing: 10
                    Pill {
                        id: go
                        objectName: "suggest"
                        primary: true
                        visible: !page.plan.thinking
                        enabled: goal.text.trim() !== "" && !page.jobs.busy
                        text: "Suggest jobs"
                        onClicked: {
                            if (!enabled)
                                return
                            page.wish = goal.text
                            page.room = room.text
                            page.jobs.propose(goal.text, page.list(room.text))
                        }
                    }
                    Pill { objectName: "stop"; visible: !!page.plan.thinking; text: "Stop"; onClicked: page.jobs.dismiss() }
                    Copy { anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 13; color: theme.quiet; text: "You can change everything before it's added." }
                }
            }
            Rectangle {
                objectName: "progress"
                visible: page.live
                anchors.right: parent.right
                width: ask.half
                height: parent.height
                radius: 22
                color: theme.panel
                border.color: theme.line
                Column {
                    id: top
                    x: 24
                    y: 20
                    width: parent.width - 48
                    spacing: 8
                    Copy { title: true; text: "How's it going?" }
                    Copy { visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: page.update.trouble ? theme.attention : theme.quiet; text: page.update.trouble || (page.update.claims ? "" : "Chief looks at every open job and tells you what needs you first.") }
                    Pill { objectName: "report"; height: 36; enabled: !page.jobs.busy && !page.update.thinking && !page.plan.thinking; text: page.update.thinking ? "Chief is looking" : page.update.claims ? "Ask again" : "Ask for an update"; onClicked: page.jobs.report() }
                }
                ListView {
                    id: claims
                    objectName: "claims"
                    x: 12
                    y: top.y + top.height + 10
                    width: parent.width - 24
                    height: gaps.y - y - 6
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: page.update.claims ?? []
                    delegate: AbstractButton {
                        id: claim
                        required property int index
                        required property var modelData
                        objectName: "claim" + modelData.job
                        width: claims.width
                        height: said.height + 34
                        Accessible.name: modelData.text + " Open " + modelData.title
                        Keys.onReturnPressed: clicked()
                        onClicked: page.visited(modelData.job)
                        background: Rectangle { radius: 12; color: claim.hovered ? theme.floor : "transparent"; border.width: claim.visualFocus ? 2 : 0; border.color: theme.focusRing }
                        contentItem: Item {
                            Copy { id: said; x: 12; y: 6; width: parent.width - 24; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: claim.modelData.text }
                            Copy { x: 12; anchors.top: said.bottom; width: parent.width - 24; elide: Text.ElideRight; font.pixelSize: 13; font.underline: true; color: theme.quiet; text: claim.modelData.title + (claim.modelData.rule === undefined ? "" : ", " + words.rules[claim.modelData.rule].toLowerCase()) }
                        }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }
                    }
                }
                Copy {
                    id: gaps
                    objectName: "gaps"
                    x: 24
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 14
                    width: parent.width - 48
                    wrapMode: Text.WordWrap
                    font.pixelSize: 13
                    color: theme.quiet
                    text: [page.update.old ? "Some of this has changed since. Ask again." : "", page.update.dropped ? "Hidden: " + page.update.dropped + (page.update.dropped === 1 ? " claim" : " claims") + " with nothing to back it up." : ""].filter(line => line).join(" ")
                }
            }
        }
    }
    Component {
        id: proposal
        FocusScope {
            id: review
            readonly property bool good: page.drafts.length > 0 && page.plan.jobs?.length === page.drafts.length && page.plan.jobs.every(job => !job.flaw) && !page.plan.trouble
            Column {
                id: summary
                width: Math.round((parent.width + 80) * 0.42)
                spacing: 6
                Copy { objectName: "outcome"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; title: true; font.pixelSize: 19; text: page.plan.outcome ?? "" }
                Copy { visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: page.plan.bounds ?? "" }
                Copy { visible: (page.plan.left ?? 0) > 0; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: "Chief suggested more than eight jobs, so the last " + page.plan.left + " aren't shown." }
                Item {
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
                model: page.drafts.length
                currentIndex: page.chosen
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
                    Copy { id: about; objectName: "about" + row.index; x: 16; anchors.top: parent.verticalCenter; width: parent.width - 32; elide: Text.ElideRight; font.pixelSize: 13; color: row.known.flaw ? theme.attention : theme.quiet; text: row.known.flaw || row.draft.owner + ", " + row.draft.paths.join(", ") + (row.known.behind ? ", takes turns with \"" + row.known.behind + "\"" : "") }
                    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: { page.choose(row.index); list.forceActiveFocus() } }
                }
            }
            Row {
                id: choices
                anchors.bottom: parent.bottom
                spacing: 8
                Pill { objectName: "approve"; primary: true; enabled: review.good && !page.jobs.busy; text: (page.state.flowing ? "Add and start " : "Add ") + page.drafts.length + (page.drafts.length === 1 ? " job" : " jobs"); onClicked: page.approve() }
                Pill { objectName: "over"; text: "Start over"; onClicked: page.jobs.dismiss() }
            }
            Rectangle {
                anchors.left: summary.right
                anchors.leftMargin: 30
                anchors.right: parent.right
                height: parent.height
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
                        sourceComponent: JobForm { people: page.state.people; job: page.drafts[page.chosen] ?? ({}); onEdited: job => page.edit(job) }
                        onTurnChanged: { active = false; active = true }
                    }
                    Copy { id: rules; objectName: "ruled"; y: editor.height + 14; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "Checked against the Practice rules: " + (page.plan.rules ?? []).map(rule => words.rules[rule].toLowerCase()).join(", ") + ". Chief can't change those." }
                }
                Row {
                    id: tools
                    x: 24
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 20
                    spacing: 8
                    Pill { objectName: "remove"; height: 36; text: "Remove this job"; onClicked: page.remove() }
                    Pill { objectName: "another"; height: 36; visible: page.drafts.length < 8; text: "Add another"; onClicked: page.another() }
                }
            }
        }
    }
}
