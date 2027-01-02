import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: host
    width: 1280
    height: 820
    ListModel { id: rows }
    Board {
        id: board
        anchors.fill: parent
        busy: false
        notice: "Sample loaded"
        sessions: rows
        projects: ({"Orbit #1": "Storefront", "Relay #1": "Storefront", "Orbit #2": "Design system", "Relay #2": "Design system"})
    }
    Component {
        id: fresh
        Board { width: 920; height: 600; busy: false; notice: ""; sessions: ListModel {} }
    }
    TestCase {
        name: "Finder"
        when: windowShown
        function init() {
            host.width = 1280
            host.height = 820
            rows.clear()
            rows.append([{provider: "Orbit", identity: 1, phase: 1, connected: true, decisions: true}, {provider: "Relay", identity: 1, phase: 0, connected: true, decisions: false},
                         {provider: "Orbit", identity: 2, phase: 0, connected: true, decisions: true}, {provider: "Relay", identity: 2, phase: 3, connected: true, decisions: false}])
            tryVerify(() => board.tasks.length === 4 && board.tasks[0].phase === 1)
            board.office = false
            board.projects = projects
            part("finder").clear()
            board.current = 0
            part("roster").forceActiveFocus()
            waitForRendering(board)
        }
        readonly property var projects: ({"Orbit #1": "Storefront", "Relay #1": "Storefront", "Orbit #2": "Design system", "Relay #2": "Design system"})
        function part(name) { return findChild(board, name) }
        function names() { return board.shown.map(task => task.agent) }
        function type(text) { for (const letter of text) keyClick(letter) }
        function test_searchMatchesEveryWord() {
            keyClick(Qt.Key_Slash)
            verify(part("search").activeFocus)
            type("relay design")
            compare(names(), ["Relay #2"])
            compare(board.selected.agent, "Relay #2")
            keyClick(Qt.Key_Escape)
            compare(names().length, 4)
            compare(board.selected.agent, "Relay #2")
            type("failed")
            compare(names(), ["Relay #2"])
            keyClick(Qt.Key_Return)
            verify(part("roster").activeFocus)
        }
        function test_projectsByKeyboard() {
            keyClick(Qt.Key_Right)
            compare(names(), ["Relay #1", "Orbit #1"])
            keyClick(Qt.Key_Right)
            compare(names(), ["Orbit #2", "Relay #2"])
            compare(board.current, 2)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Down)
            compare(board.current, 3)
            keyClick(Qt.Key_Escape)
            compare(names().length, 4)
            compare(board.current, 3)
        }
        function test_nextWaiting() {
            keyClick(Qt.Key_N)
            compare(board.current, 1)
            keyClick(Qt.Key_N)
            compare(board.current, 2)
            keyClick(Qt.Key_N)
            compare(board.current, 1)
            keyClick(Qt.Key_End)
            compare(board.current, 3)
            keyClick(Qt.Key_Home)
            compare(board.current, 1)
        }
        function test_nextWaitingInTheOffice() {
            board.office = true
            board.current = 0
            part("room").forceActiveFocus()
            keyClick(Qt.Key_N)
            compare(board.current, 1)
            board.office = false
        }
        function test_whoeverNeedsYouIsOnTop() {
            compare(names(), ["Relay #1", "Orbit #2", "Orbit #1", "Relay #2"])
            tryVerify(() => headings().includes("Needs you"))
            rows.setProperty(1, "phase", 1)
            compare(names(), ["Orbit #2", "Orbit #1", "Relay #1", "Relay #2"])
        }
        function test_clickInFilteredListPicksThatSession() {
            mouseClick(part("chip Design system"))
            const list = part("roster")
            mouseClick(list.itemAtIndex(1))
            compare(board.selected.agent, "Relay #2")
            compare(board.current, 3)
        }
        function test_noMatchShowsNoDetails() {
            keyClick(Qt.Key_Slash)
            type("zzz")
            compare(names(), [])
            compare(board.inspected, null)
            verify(part("nothing").visible)
            verify(!part("figure").visible)
            compare(board.current, 0)
            waitForRendering(board)
            mouseClick(part("reset"))
            compare(names().length, 4)
            compare(board.inspected.agent, "Orbit #1")
        }
        function test_answeredSessionLeavesWithoutSwitching() {
            mouseClick(part("waiting"))
            compare(names(), ["Relay #1", "Orbit #2"])
            compare(board.selected.agent, "Relay #1")
            rows.setProperty(1, "phase", 1)
            compare(names(), ["Orbit #2"])
            compare(board.selected.agent, "Relay #1")
            compare(board.inspected, null)
        }
        function test_filtersStayInTheList() {
            keyClick(Qt.Key_Right)
            compare(names().length, 2)
            board.office = true
            compare(names().length, 4)
            board.office = false
            compare(names().length, 2)
        }
        function test_scope() {
            board.current = 1
            compare(part("fact Project").text, "Storefront")
            compare(part("fact Agent").text, "Relay")
            compare(part("fact Session").text, "#1")
            compare(part("fact Answer").text, "In Relay's own app")
            board.current = 0
            compare(part("fact Answer"), null)
            rows.setProperty(0, "phase", 0)
            compare(part("fact Answer").text, "Here in the app")
        }
        function headings(owner = board, name = "roster") {
            const found = []
            const look = item => {
                if (item.objectName === "heading" && item.visible)
                    found.push(item.section)
                item.children.forEach(look)
            }
            look(findChild(owner, name).contentItem)
            return found
        }
        function test_eachProjectIsHeadedOnce() {
            host.width = 920
            host.height = 600
            for (let i = 3; i < 12; ++i)
                rows.append({provider: "Orbit", identity: i, phase: 1, connected: true, decisions: true})
            const map = {}
            for (let i = 0; i < rows.count; ++i)
                map[rows.get(i).provider + " #" + rows.get(i).identity] = i < 6 ? "Storefront" : "Design system"
            board.projects = map
            const check = where => {
                waitForRendering(board)
                const seen = headings()
                verify(seen.length > 0)
                compare(seen.length, new Set(seen).size, where + ": " + seen)
            }
            for (const at of [3, 7, rows.count - 1]) {
                board.current = 0
                check("top")
                board.current = at
                check("jump to " + at)
                board.projects = Object.assign({}, map)
                check("reload at " + at)
                board.current = 0
                check("top again")
                board.projects = Object.assign({}, map)
                board.current = at
                check("reload and jump to " + at)
                part("finder").project = board.selected.project
                check("filter at " + at)
                part("finder").project = ""
                check("clear at " + at)
            }
        }
        function test_headingsWhenFilledBeforeDrawing_data() { return [{tag: "roster"}, {tag: "lanes"}] }
        function test_headingsWhenFilledBeforeDrawing(data) {
            for (let at = 0; at < 7; ++at) {
                const made = createTemporaryObject(fresh, host, {timeline: data.tag === "lanes"})
                const map = {}
                for (let i = 0; i < 7; ++i) {
                    map["Orbit #" + i] = i < 5 ? "Storefront" : "Design system"
                    made.sessions.append({provider: "Orbit", identity: i, phase: 1, connected: true, decisions: true})
                }
                made.projects = map
                made.current = at
                waitForRendering(made)
                const seen = headings(made, data.tag)
                verify(seen.length > 0)
                compare(seen.length, new Set(seen).size, "at " + at + ": " + seen)
                made.destroy()
            }
        }
        function test_smallWindowKeepsFacts() {
            host.width = 920
            host.height = 600
            waitForRendering(board)
            const fact = part("fact Checks")
            const panel = part("details")
            verify(fact.mapToItem(panel, 0, fact.height).y <= panel.height, "facts are cut off")
        }
    }
}
