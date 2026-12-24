import QtQuick
import QtTest
import "../../src/desktop"

Item {
    width: 1040
    height: 660
    Board {
        id: board
        anchors.fill: parent
        busy: false
        notice: "Restored"
        sessions: ListModel {
            ListElement { provider: "<b>Orbit</b>"; identity: 7; phase: 0; connected: true }
            ListElement { provider: "Relay"; identity: 7; phase: 1; connected: true }
        }
    }
    SignalSpy { id: spy; target: board; signalName: "requested" }
    TestCase {
        name: "OfflineBoard"
        when: windowShown
        function test_headlineAndPose() {
            compare(board.headline, "1 session needs you.")
            compare(board.breakdown, "1 running")
            let list = findChild(board, "roster")
            let figure = findChild(board, "figure")
            list.currentIndex = 0
            verify(figure.raised)
            board.sessions.setProperty(0, "connected", false)
            verify(!figure.raised)
            compare(board.headline, "Nothing needs you.")
            compare(board.breakdown, "1 running, 1 disconnected")
            board.sessions.setProperty(0, "connected", true)
            list.currentIndex = 1
            verify(!figure.raised)
            list.currentIndex = 0
        }
        function test_keyboard() {
            let list = findChild(board, "roster")
            list.forceActiveFocus()
            tryCompare(list,"currentIndex",0)
            compare(board.selected.provider,"<b>Orbit</b>")
            let plain = false
            for (const item of board.selected.children) {
                if (item.text && item.text.indexOf("<b>Orbit</b>") === 0)
                    plain = item.textFormat === Text.PlainText
            }
            verify(plain)
            keyClick(Qt.Key_Down)
            compare(board.selected.provider,"Relay")
            keyClick(Qt.Key_Up)
            compare(list.currentIndex,0)
            keyClick(Qt.Key_Tab)
            tryCompare(findChild(board,"replay"),"activeFocus",true)
            keyClick(Qt.Key_Return)
            compare(spy.count,1)
        }
    }
}
