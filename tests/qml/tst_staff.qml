import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: desk
    width: 1040
    height: 660
    property var bots: []
    Staff { id: staff; bots: desk.bots }
    Board {
        id: board
        anchors.fill: parent
        busy: false
        notice: "Sample loaded"
        sessions: ListModel { ListElement { provider: "Relay"; identity: 7; phase: 1; connected: true } }
        staff: staff.members
    }
    SignalSpy { id: opened; target: board; signalName: "opened" }
    SignalSpy { id: hired; target: board; signalName: "hired" }
    TestCase {
        name: "Staff"
        when: windowShown
        function bot(key, more) {
            return Object.assign({ key, role: "Builder", title: "Job " + key, tone: 1, reason: "A builder is on it.", project: "shop", place: "Shop", job: 1, plan: false, weigh: false }, more)
        }
        function part(name) { return findChild(board, name) }
        function init() {
            desk.bots = []
            board.office = false
            opened.clear()
            hired.clear()
        }
        function test_aBotStaysTheSameBot() {
            desk.bots = [bot("a"), bot("b")]
            board.current = 1
            const before = staff.members, second = staff.members[1]
            desk.bots = [bot("b", { tone: 0, role: "Reviewer" }), bot("a")]
            verify(staff.members === before)
            compare(board.selected, second)
            compare(second.tone, 0)
            compare(second.role, "Reviewer")
            desk.bots = [bot("b"), bot("c")]
            compare(staff.members.map(one => one.key), ["b", "c"])
            compare(staff.members[0], second)
            compare(board.selected, second)
        }
        function test_stuckBotsNeedYouToo() {
            desk.bots = [bot("a"), bot("b", { tone: 3 }), bot("c", { tone: 0 })]
            compare(board.headline, "2 bots need you.")
            compare(board.breakdown, "1 working")
            compare(board.shown.map(one => one.key), ["b", "c", "a"])
            verify(staff.members[1].wanted && staff.members[2].wanted && !staff.members[0].wanted)
            board.current = 0
            board.seek()
            verify(board.selected.key !== "a")
        }
        function test_openingABot() {
            desk.bots = [bot("a", { tone: 0, weigh: true, job: 9 })]
            part("openListed").clicked()
            compare(opened.count, 1)
            compare(opened.signalArguments[0][0].work, 9)
            part("roster").forceActiveFocus()
            keyClick(Qt.Key_Return)
            compare(opened.count, 2)
            board.office = true
            verify(part("openBot").visible)
            part("openBot").clicked()
            compare(opened.count, 3)
        }
        function test_nobodyWorking() {
            compare(board.tasks.length, 0)
            compare(board.headline, "Nothing needs you.")
            verify(!part("replay").visible)
            board.office = true
            verify(part("vacant").visible && !part("openBot").visible)
            part("hire").clicked()
            compare(hired.count, 1)
            compare(opened.count, 0)
        }
    }
}
