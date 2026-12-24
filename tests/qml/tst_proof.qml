import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: host
    width: 1280
    height: 820
    Component {
        id: maker
        Board {
            property var desk
            property var kept: ({})
            property var visit: null
            anchors.fill: parent
            focus: true
            sessions: desk.sessions
            events: desk.events
            busy: desk.busy
            notice: desk.notice
            verdicts: desk.verdicts
            seats: desk.seats
            onSeated: seats => { kept = seats; desk.keepSeats(seats) }
            onVisited: (project, rule) => visit = [project, rule]
        }
    }
    TestCase {
        name: "Proof"
        when: windowShown
        property var board
        function open(desk) {
            const made = createTemporaryObject(maker, host, {desk})
            tryVerify(() => made.tasks.length === 6)
            tryVerify(() => Object.keys(made.kept).length === 2)
            return made
        }
        function init() {
            host.width = 1280
            host.height = 820
            board = open(workshop.freshOffice())
            choose("Orbit #8")
        }
        function choose(agent) { board.current = board.tasks.findIndex(task => task.agent === agent) }
        function views() { return [{tag: "list"}, {tag: "office"}, {tag: "timeline"}] }
        function show(view) {
            board.office = view === "office"
            board.timeline = view === "timeline"
            waitForRendering(board)
        }
        function links(item) {
            return Array.from(item.children).reduce((all, child) => !child.visible ? all : all.concat(child.objectName === "proof" ? [child] : [], links(child)), [])
        }
        function test_sameAnswerEverywhere_data() { return views() }
        function test_sameAnswerEverywhere(data) {
            show(data.tag)
            const found = links(board)
            compare(found.length, 1)
            compare(board.selected.status, "Finished")
            compare(findChild(found[0].parent, "fact Proof").text, "Waiting for proof, 1 warning")
            compare(findChild(found[0].parent.parent, "fact To do").text, "Get a second opinion")
            found[0].forceActiveFocus()
            keyClick(Qt.Key_Return)
            tryVerify(() => findChild(board, "obligations")?.activeFocus)
            compare(findChild(board, "verdict").text, "Waiting for proof, 1 warning")
            compare(findChild(board, "obligations").currentItem.objectName, "obligation7")
            keyClick(Qt.Key_Escape)
            verify(!board.proving)
            compare(board.selected.agent, "Orbit #8")
            const home = findChild(board, data.tag === "list" ? "roster" : data.tag === "office" ? "room" : "timeline")
            tryVerify(() => home.activeFocus)
        }
        function test_opensTheRule() {
            board.proving = true
            tryVerify(() => findChild(board, "obligations")?.activeFocus)
            keyClick(Qt.Key_Return)
            compare(board.visit, ["sample-design", 7])
            verify(!board.proving)
        }
        function test_selectionNeverKeepsOldProof() {
            board.proving = true
            tryVerify(() => findChild(board, "verdict") !== null)
            choose("Relay #9")
            verify(!board.proving)
            board.proving = true
            tryCompare(findChild(board, "verdict"), "text", "Blocked, 1 warning")
        }
        function test_runningTasksAreNotNagged() {
            choose("Relay #7")
            compare(findChild(board, "fact To do"), null)
            verify(!board.selected.summary.includes("proof"))
        }
        function test_seatsSurviveRestart() {
            const seats = {"Storefront": {"Orbit #7": 2, "Relay #7": 0, "Relay #9": 1}, "Design system": {"Orbit #8": 1, "Orbit #10": 2, "Relay #11": 0}}
            board.desk.keepSeats(seats)
            const next = open(workshop.sameOffice())
            compare(next.kept, seats)
            wait(50)
            compare(workshop.sameOffice().seats, seats)
        }
    }
}
