import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: host
    width: 1040
    height: 660
    ListModel { id: rows }
    Board {
        id: board
        anchors.fill: parent
        busy: false
        notice: ""
        office: true
        sessions: rows
    }
    TestCase {
        name: "Office"
        when: windowShown
        function fill(count) {
            rows.clear()
            for (let i = 0; i < count; ++i)
                rows.append({provider: i % 2 ? "Relay" : "A provider with a very long name", identity: 7, phase: i % 5, connected: i !== 5})
            board.current = 0
            tryCompare(board.tasks, "length", count)
            waitForRendering(board)
        }
        function seat(i) { return findChild(board, "seat" + i) }
        function init() { host.width = 1040; host.height = 660; fill(6) }
        function test_onlyLiveDecisionRaisesHand() {
            for (let i = 0; i < 6; ++i)
                compare(findChild(seat(i), "bot").raised, i === 0)
            compare(findChild(seat(5), "status").text, "Disconnected")
            rows.setProperty(0, "connected", false)
            verify(!findChild(seat(0), "bot").raised)
            compare(findChild(seat(0), "status").text, "Disconnected")
        }
        function test_leavingMidMoveIsSafe() {
            const room = findChild(board, "room")
            verify(room.motion)
            rows.setProperty(0, "phase", 1)
            rows.setProperty(1, "phase", 0)
            wait(60)
            rows.setProperty(1, "connected", false)
            compare(findChild(seat(1), "status").text, "Disconnected")
            verify(!findChild(seat(1), "bot").raised)
            rows.remove(0)
            wait(60)
            host.width = 700
            host.height = 480
            board.office = false
            compare(findChild(board, "roster").count, 5)
            board.office = true
            tryCompare(board.tasks, "length", 5)
            waitForRendering(board)
            compare(findChild(seat(0), "status").text, "Disconnected")
        }
        function test_selectionSurvivesViews() {
            mouseClick(seat(3))
            compare(board.current, 3)
            compare(board.selected.job, "Run checkout tests")
            board.office = false
            compare(findChild(board, "roster").currentIndex, 3)
            verify(!findChild(board, "room").visible)
            board.office = true
            compare(board.current, 3)
        }
        function flat() { return findChild(board, "flat") }
        function test_projectGrouping() {
            board.current = 1
            board.projects = ({"Relay #7": "Build"})
            compare(flat().rows.length, 2)
            compare(flat().rows[0].project, "Unassigned")
            compare(flat().rows[1].project, "Build")
            compare(flat().rows[1].total, 3)
            compare(board.tasks[3].index, 1)
            compare(board.current, 3)
            compare(flat().clusters, true)
            board.projects = ({})
            compare(board.current, 1)
        }
        function test_zoom() {
            const view = flat(), station = seat(1)
            const x = station.x + station.width / 2, y = station.y + 2
            mouseWheel(view, x, y, 0, 120)
            tryVerify(() => view.zoom > 1)
            fuzzyCompare(view.zoom, Math.exp(120 / 650), 0.001)
            fuzzyCompare(station.x + station.width / 2, x, 1)
            fuzzyCompare(station.y + 2 * view.zoom, y, 1)
            mouseClick(station)
            compare(board.current, 1)
            view.magnify(9, x, y)
            compare(view.zoom, 2.4)
            const before = view.panX
            mouseDrag(view, view.width / 2, view.height / 2, 60, 20)
            verify(view.panX > before)
            findChild(board, "fit").clicked()
            compare(view.zoom, 1)
            compare(view.panX, 0)
            compare(view.panY, 0)
        }
        function test_largeRoster() {
            fill(37)
            findChild(board, "room").forceActiveFocus()
            compare(flat().places.length, 10)
            keyClick(Qt.Key_PageDown)
            compare(board.current, 10)
            compare(flat().page, 1)
            board.current = 36
            compare(flat().page, 3)
            verify(seat(36) !== null)
            compare(flat().places.length, 7)
            keyClick(Qt.Key_PageUp)
            compare(board.current, 20)
            fill(2)
            compare(flat().page, 0)
        }
        function test_keyboard() {
            let room = findChild(board, "room")
            room.forceActiveFocus()
            keyClick(Qt.Key_Right)
            compare(board.current, 1)
            keyClick(Qt.Key_Down)
            compare(board.current, 1 + flat().columns)
            keyClick(Qt.Key_Down)
            compare(board.current, 1 + flat().columns)
            keyClick(Qt.Key_Up)
            keyClick(Qt.Key_Left)
            keyClick(Qt.Key_Left)
            compare(board.current, 0)
        }
        function test_replacedSampleRefreshesBothViews() {
            rows.clear()
            tryCompare(board.tasks, "length", 0)
            compare(board.headline, "Nothing needs you.")
            compare(board.selected, null)
            fill(2)
            compare(board.headline, "1 session needs you.")
            compare(findChild(board, "roster").count, 2)
        }
        function test_labelsNeverOverlap_data() {
            return [{tag: "six", count: 6, w: 1040, h: 660}, {tag: "six narrow", count: 6, w: 920, h: 600},
                    {tag: "ten", count: 10, w: 1040, h: 660}, {tag: "ten narrow", count: 10, w: 920, h: 600}]
        }
        function test_labelsNeverOverlap(data) {
            host.width = data.w
            host.height = data.h
            fill(data.count)
            let room = findChild(board, "room"), boxes = []
            for (let i = 0; i < data.count; ++i) {
                let label = findChild(seat(i), "label"), bot = findChild(seat(i), "bot")
                let box = label.mapToItem(room, 0, 0, label.width, label.height)
                verify(box.x >= 0 && box.y >= 0 && box.right <= room.width && box.bottom <= room.height, "inside " + i)
                verify(bot.height >= 48, "bot size " + bot.height)
                verify(!findChild(seat(i), "status").truncated, "status " + i)
                for (const other of boxes)
                    verify(box.right <= other.x || other.right <= box.x || box.bottom <= other.y || other.bottom <= box.y, "overlap " + i)
                boxes.push(box)
            }
        }
    }
}
