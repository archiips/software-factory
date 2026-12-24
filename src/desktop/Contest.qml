pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

FocusScope {
    id: page
    required property var arena
    property bool use3D: false
    readonly property var state: arena.state
    readonly property string stage: state.stage
    readonly property bool playing: ["ready", "search", "question"].includes(stage)
    readonly property bool searching: stage === "search"
    readonly property var titles: ({list: "List", office: "Office", timeline: "Timeline"})
    property string picked: ""
    signal closed
    function start() {
        board.restart()
        arena.go()
        board.forceActiveFocus()
    }
    function confirm() {
        if (searching && board.inspected)
            arena.choose(board.inspected.agent)
    }
    function close() {
        arena.leave()
        closed()
    }
    onStageChanged: {
        picked = ""
        if (stage === "search")
            return
        Qt.callLater(() => (sheet.item as Item)?.forceActiveFocus())
    }
    Keys.onEscapePressed: close()
    Keys.onReturnPressed: confirm()
    Theme { id: theme }
    Board {
        id: board
        objectName: "arena"
        anchors.fill: parent
        visible: page.playing
        focus: page.searching
        enabled: page.searching
        use3D: page.use3D
        bare: true
        busy: false
        notice: ""
        sessions: page.arena.sessions
        events: page.arena.events
        projects: page.state.projects ?? ({})
        duties: page.state.jobs ?? ({})
        office: page.state.view === "office"
        timeline: page.state.view === "timeline"
    }
    Rectangle {
        anchors.fill: parent
        visible: !page.searching
        color: theme.page
        MouseArea { anchors.fill: parent }
    }
    Rectangle {
        id: bar
        objectName: "bar"
        visible: page.searching
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        width: task.implicitWidth + submit.width + 44
        height: 56
        radius: 28
        color: theme.panel
        border.color: page.state.wrong > 0 ? theme.shells[0] : theme.line
        border.width: page.state.wrong > 0 ? 2 : 1
        Copy {
            id: task
            objectName: "task"
            x: 24
            anchors.verticalCenter: parent.verticalCenter
            text: (page.state.wrong > 0 ? "Not that one. " : "") + "Find who needs you on " + (page.state.project ?? "")
            font.pixelSize: 15
            font.weight: Font.Medium
        }
        Pill {
            id: submit
            objectName: "submit"
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            primary: true
            text: "This one ⏎"
            Accessible.name: "This one"
            enabled: board.inspected !== null
            onClicked: page.confirm()
        }
    }
    Glyph {
        objectName: "leave"
        anchors.right: parent.right
        anchors.rightMargin: 60
        y: 14
        text: "Leave the comparison"
        drawing: "M5 5l10 10 M15 5l-10 10"
        onClicked: page.close()
    }
    Loader {
        id: sheet
        objectName: "sheet"
        anchors.centerIn: parent
        width: Math.min(parent.width - 80, page.stage === "results" ? 720 : 520)
        focus: !page.searching
        visible: !page.searching
        sourceComponent: ({intro: intro, ready: ready, question: question, favorite: favorite, results: results})[page.stage] ?? null
        onLoaded: (item as Item).forceActiveFocus()
    }
    component Sheet: FocusScope {
        id: card
        property string heading
        property string body
        property int face: -1
        default property alias content: inside.data
        width: sheet.width
        implicitHeight: inside.height
        height: implicitHeight
        Column {
            id: inside
            width: parent.width
            spacing: 14
            Image { visible: card.face >= 0; width: 92; height: 92; mipmap: true; source: card.face >= 0 ? "art/studio/" + card.face + ".png" : "" }
            Copy { width: parent.width; hero: true; font.pixelSize: 34; wrapMode: Text.WordWrap; text: card.heading }
            Copy { visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 16; color: theme.quiet; text: card.body }
        }
    }
    Component {
        id: intro
        Sheet {
            face: 0
            heading: "Which view works best for you?"
            body: "Six short rounds, about two minutes. You get each view twice. In every round, find the agent that needs you on one project, select it and press Return.\n\nAnother project also has an agent waiting, so check before you choose. The clock starts when you press Start and nothing here reaches a real agent."
            Row {
                topPadding: 8
                spacing: 10
                Pill { objectName: "begin"; focus: true; primary: true; text: "Begin"; onClicked: page.arena.begin() }
                Pill { objectName: "past"; visible: !!page.state.scores; text: "See last results"; onClicked: page.arena.review() }
                Pill { text: "Not now"; onClicked: page.close() }
            }
            Copy { visible: text !== ""; text: page.state.trouble; color: theme.danger }
        }
    }
    Component {
        id: ready
        Sheet {
            face: 1
            heading: "Find who needs you on " + (page.state.project ?? "") + "."
            body: "Round " + page.state.round + " of " + page.state.total + ", in the " + (page.titles[page.state.view] ?? "").toLowerCase() + ". " + ({
                list: "Use the arrow keys, search with /, or press N for the next agent waiting.",
                office: "Click a bot, or use the arrow keys. Drag to look around.",
                timeline: "Use the up and down arrows, or click a row. Amber means waiting."
            }[page.state.view] ?? "")
            Pill { objectName: "start"; focus: true; primary: true; text: "Start"; onClicked: page.start() }
        }
    }
    Component {
        id: question
        Sheet {
            face: 0
            heading: page.picked === "" ? "That's the one. Which agent was it?" : "Could you answer its request from the app?"
            body: page.picked === "" ? "The clock has stopped. Answer from memory." : "Some agents support approvals and some don't."
            Flow {
                width: parent.width
                topPadding: 6
                spacing: 10
                visible: page.picked === ""
                Repeater {
                    model: page.state.choices ?? []
                    Pill {
                        required property string modelData
                        required property int index
                        objectName: "agent" + index
                        focus: index === 0
                        text: modelData
                        onClicked: { page.picked = modelData; yes.forceActiveFocus() }
                    }
                }
            }
            Row {
                topPadding: 6
                spacing: 10
                visible: page.picked !== ""
                Pill { id: yes; objectName: "yes"; text: "Yes"; onClicked: page.arena.answer(page.picked, true) }
                Pill { objectName: "no"; text: "No"; onClicked: page.arena.answer(page.picked, false) }
                Pill { objectName: "unsure"; text: "Not sure"; onClicked: page.arena.unsure(page.picked) }
            }
        }
    }
    Component {
        id: favorite
        Sheet {
            face: 2
            heading: "Which one would you keep open while you work?"
            body: "Go with your gut. Your times come next."
            Row {
                topPadding: 6
                spacing: 10
                Repeater {
                    model: ["list", "office", "timeline"]
                    Pill {
                        required property string modelData
                        required property int index
                        objectName: "favor " + modelData
                        focus: index === 0
                        text: page.titles[modelData]
                        onClicked: page.arena.favor(modelData)
                    }
                }
            }
        }
    }
    Component {
        id: results
        Sheet {
            id: tally
            readonly property string best: page.state.suggestion ?? ""
            heading: best !== "" ? page.titles[best] + " worked best." : "No clear winner this time."
            body: best !== "" ? "It was the fastest view where you made no mistakes. You said you'd keep the " + (page.titles[page.state.favorite] ?? "").toLowerCase() + " open." : "Every view had a wrong pick or a missed question, so speed doesn't settle it. The list is the safe choice until you try again."
            Rectangle {
                width: parent.width
                height: rows.height + 24
                radius: 20
                color: theme.panel
                border.color: theme.line
                Column {
                    id: rows
                    x: 22
                    y: 12
                    width: parent.width - 44
                    RowLayout {
                        width: parent.width
                        height: 34
                        Copy { Layout.preferredWidth: 130; text: "View"; color: theme.quiet; font.pixelSize: 13 }
                        Copy { Layout.preferredWidth: 130; text: "Average time"; color: theme.quiet; font.pixelSize: 13 }
                        Copy { Layout.preferredWidth: 110; text: "Wrong picks"; color: theme.quiet; font.pixelSize: 13 }
                        Copy { Layout.fillWidth: true; text: "Questions right"; color: theme.quiet; font.pixelSize: 13 }
                    }
                    Repeater {
                        model: page.state.scores ?? []
                        RowLayout {
                            id: row
                            required property var modelData
                            objectName: "score " + modelData.view
                            width: rows.width
                            height: 50
                            Copy { Layout.preferredWidth: 130; title: true; font.pixelSize: 18; text: page.titles[row.modelData.view] }
                            Copy { Layout.preferredWidth: 130; font.pixelSize: 16; font.weight: Font.Medium; text: row.modelData.seconds.toFixed(1) + " s" }
                            Copy { Layout.preferredWidth: 110; font.pixelSize: 16; font.weight: Font.Medium; color: row.modelData.wrong ? theme.danger : theme.ink; text: row.modelData.wrong }
                            Copy { Layout.fillWidth: true; font.pixelSize: 16; font.weight: Font.Medium; color: row.modelData.understood < row.modelData.rounds ? theme.danger : theme.ink; text: row.modelData.understood + " of " + row.modelData.rounds }
                            Pill {
                                id: keep
                                readonly property bool chosen: page.arena.home === row.modelData.view
                                objectName: "adopt " + row.modelData.view
                                focus: row.modelData.view === (tally.best || "list")
                                primary: !chosen && row.modelData.view === (tally.best || "list")
                                enabled: !chosen
                                text: chosen ? "Opens first" : "Open this first"
                                onClicked: page.arena.adopt(row.modelData.view)
                            }
                        }
                    }
                }
            }
            Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "Two rounds per view is a hint, not proof. These results describe you on this Mac today." }
            Copy { visible: text !== ""; text: page.state.trouble; color: theme.danger }
            Row {
                spacing: 10
                Pill { objectName: "done"; text: "Done"; onClicked: page.close() }
                Pill { objectName: "again"; text: "Try again"; onClicked: page.arena.begin() }
            }
        }
    }
}
