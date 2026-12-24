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
        function test_keyboard() {
            let room = findChild(board, "room")
            room.forceActiveFocus()
            keyClick(Qt.Key_Right)
            compare(board.current, 1)
            keyClick(Qt.Key_Down)
            compare(board.current, 1 + room.columns)
            keyClick(Qt.Key_Down)
            compare(board.current, 1 + room.columns)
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
