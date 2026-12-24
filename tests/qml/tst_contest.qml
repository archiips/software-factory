import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: host
    width: 1280
    height: 820
    QtObject {
        id: referee
        property var state: ({stage: "intro", trouble: ""})
        property var sessions: ListModel {}
        property var events: ListModel {}
        property string home: ""
        property var calls: []
        function note(...call) { calls = calls.concat([call]) }
        function show(stage, view) {
            state = {stage, view, round: 1, total: 6, wrong: 0, trouble: "", project: "Payments", projects: {"Orbit #3": "Search", "Relay #3": "Search", "Relay #4": "Payments"}, jobs: {"Relay #4": "Fix login redirect"}, choices: ["Orbit #3", "Relay #3", "Relay #4", "Orbit #4"],
                favorite: "office", suggestion: "list", scores: ["list", "office", "timeline"].map(view => ({view, seconds: 2.5, wrong: 0, understood: 2, rounds: 2}))}
        }
        function begin() { note("begin"); show("ready", "list") }
        function go() { note("go"); show("search", state.view) }
        function choose(agent) { note("choose", agent) }
        function answer(agent, yes) { note("answer", agent, yes) }
        function unsure(agent) { note("unsure", agent) }
        function favor(view) { note("favor", view) }
        function adopt(view) { home = view }
        function review() { note("review") }
        function leave() { note("leave") }
    }
    Contest {
        id: page
        anchors.fill: parent
        focus: true
        arena: referee
    }
    SignalSpy { id: closed; target: page; signalName: "closed" }
    TestCase {
        name: "Contest"
        when: windowShown
        function init() {
            host.width = 1280
            host.height = 820
            referee.sessions.clear()
            referee.sessions.append([{provider: "Orbit", identity: 3, phase: 1, connected: true, decisions: true}, {provider: "Relay", identity: 3, phase: 0, connected: true, decisions: false}, {provider: "Relay", identity: 4, phase: 0, connected: true, decisions: false}])
            referee.state = {stage: "intro", trouble: ""}
            referee.calls = []
            closed.clear()
            page.forceActiveFocus()
            waitForRendering(page)
        }
        function part(name) { return findChild(page, name) }
        function focused(name) { tryVerify(() => part(name)?.activeFocus, 1000, name + " has no focus") }
        function test_wholeRoundByKeyboard_data() { return [{tag: "list", down: Qt.Key_Down}, {tag: "office", down: Qt.Key_Right}, {tag: "timeline", down: Qt.Key_Down}] }
        function test_wholeRoundByKeyboard(data) {
            focused("begin")
            keyClick(Qt.Key_Return)
            referee.show("ready", data.tag)
            focused("start")
            verify(!part("bar").visible)
            keyClick(Qt.Key_Return)
            compare(part("arena").current, 0)
            verify(part("bar").visible)
            keyClick(data.down)
            keyClick(data.down)
            compare(part("arena").selected.job, "Fix login redirect")
            keyClick(Qt.Key_Return)
            compare(referee.calls, [["begin"], ["go"], ["choose", "Relay #4"]])
            referee.show("question", data.tag)
            focused("agent0")
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Return)
            focused("yes")
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Return)
            compare(referee.calls[3], ["answer", "Relay #4", false])
        }
        function test_hiddenSelectionCannotBeSubmitted() {
            referee.show("search", "list")
            part("arena").forceActiveFocus()
            part("roster").forceActiveFocus()
            keyClick(Qt.Key_Slash)
            for (const letter of "zzz")
                keyClick(letter)
            keyClick(Qt.Key_Return)
            verify(!part("submit").enabled)
            keyClick(Qt.Key_Return)
            compare(referee.calls, [])
        }
        function test_boardIsCoveredBetweenRounds() {
            referee.show("ready", "list")
            verify(!part("arena").enabled)
            referee.show("search", "list")
            verify(part("arena").enabled)
            verify(!part("replay").visible)
        }
        function test_results() {
            referee.show("results", "list")
            focused("adopt list")
            keyClick(Qt.Key_Return)
            compare(referee.home, "list")
            verify(!part("adopt list").enabled)
            compare(part("adopt list").text, "Opens first")
            referee.home = ""
        }
        function test_escapeLeaves() {
            referee.show("search", "timeline")
            part("lanes").forceActiveFocus()
            keyClick(Qt.Key_Escape)
            compare(referee.calls, [["leave"]])
            compare(closed.count, 1)
        }
        function test_barFitsSmallWindow() {
            host.width = 920
            host.height = 600
            referee.show("search", "office")
            referee.state = Object.assign({}, referee.state, {project: "Design system", wrong: 2})
            waitForRendering(page)
            verify(part("bar").x >= 12 && part("bar").width <= 620, "bar is " + part("bar").width)
        }
    }
}
