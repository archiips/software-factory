import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: host
    width: 1280
    height: 820
    ListModel { id: rows }
    ListModel { id: past }
    Board {
        id: board
        anchors.fill: parent
        busy: false
        notice: ""
        timeline: true
        sessions: rows
        events: past
        projects: ({"Orbit #7": "Storefront", "Relay #7": "Storefront", "Orbit #8": "Design system"})
    }
    TestCase {
        name: "Timeline"
        when: windowShown
        readonly property var trace: [["Orbit", 7, 0, 0], ["Relay", 7, 0, 0], ["Orbit", 8, 0, 0], ["Orbit", 7, 1, 0], ["Orbit", 7, 1, 2], ["Orbit", 8, 2, 0], ["Orbit", 8, 1, 3]]
        function init() {
            host.width = 1280
            rows.clear()
            past.clear()
            tryVerify(() => board.moments.length === 0)
            rows.append([{provider: "Orbit", identity: 7, phase: 0, connected: true}, {provider: "Relay", identity: 7, phase: 1, connected: true}, {provider: "Orbit", identity: 8, phase: 2, connected: true}])
            for (const [provider, identity, kind, outcome] of trace)
                past.append({provider, identity, kind, outcome})
            board.timeline = true
            board.office = false
            tryVerify(() => board.moments.length === trace.length)
            tryVerify(() => board.tasks.length === 3)
            board.current = 0
            view().marked = -1
            waitForRendering(board)
        }
        function view() { return findChild(board, "timeline") }
        function part(lane, name) { return findChild(findChild(board, lane), name) }
        function test_eventsStayWithTheirSession() {
            compare(view().stories.map(s => s.map(e => e.step)), [[0, 3, 4], [1], [2, 5, 6]])
            compare(view().stories[0].map(e => e.text), ["Started work", "Asked for your decision", "Asked for your decision again. Repeat ignored."])
        }
        function test_onlyOpenWorkReachesTheEnd() {
            const pitch = view().pitch
            const reach = (lane, step) => { const s = part(lane, "stretch" + step); return s.x + s.width }
            fuzzyCompare(reach("lane0", 3), 7 * pitch, 0.5)
            fuzzyCompare(reach("lane1", 1), 7 * pitch, 0.5)
            compare(part("lane2", "stretch5").width, 0)
            compare(part("lane0", "stretch4"), null)
            compare(part("lane0", "ending").text, "Waiting for you")
            compare(part("lane2", "ending").text, "Finished, not checked")
        }
        function test_keyboard() {
            findChild(board, "lanes").forceActiveFocus()
            keyClick(Qt.Key_Right)
            compare(view().marked, 0)
            keyClick(Qt.Key_Right)
            compare(view().marked, 3)
            keyClick(Qt.Key_Down)
            compare(board.current, 1)
            compare(view().marked, -1)
            keyClick(Qt.Key_Left)
            compare(view().marked, 1)
        }
        function test_clickEventSelectsSession() {
            mouseClick(part("lane2", "event5"))
            compare(board.current, 2)
            compare(view().marked, 5)
        }
        function test_selectionSurvivesViews() {
            mouseClick(findChild(board, "lane2"), 30, 20)
            compare(board.selected.agent, "Orbit #8")
            board.timeline = false
            verify(!view().visible)
            compare(findChild(board, "roster").currentIndex, 2)
            board.office = true
            compare(board.current, 2)
        }
        function test_longHistoryScrolls() {
            host.width = 920
            for (let i = 0; i < 60; ++i)
                past.append({provider: "Relay", identity: 7, kind: 1, outcome: 2})
            tryVerify(() => board.moments.length === 67)
            const lanes = findChild(board, "lanes")
            verify(lanes.contentWidth > lanes.width)
            board.current = 1
            lanes.forceActiveFocus()
            keyClick(Qt.Key_Left)
            compare(view().marked, 66)
            const node = part("lane1", "event66")
            const at = node.mapToItem(lanes, 0, 0)
            compare(part("lane0", "caption").text, "Orbit #7, needs you")
            const log = findChild(board, "story")
            verify(log.contentY > 0)
            const row = log.itemAtIndex(view().story.length - 1)
            verify(row !== null)
            tryVerify(() => row.y >= log.contentY - 1 && row.y + row.height <= log.contentY + log.height + 1)
            verify(at.x > view().margin && at.x + node.width <= lanes.width, "at " + at.x)
        }
        function test_replacedHistoryClearsMark() {
            view().marked = 3
            past.clear()
            tryVerify(() => board.moments.length === 0)
            compare(view().marked, -1)
            compare(part("lane0", "ending").text, "Nothing recorded yet")
        }
    }
}
