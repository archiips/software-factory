import QtQuick
import QtTest
import "../../src/desktop"

Item {
    QtObject {
        id: office
        property var sessions: ListModel {}
        property bool busy: false
        property string notice: ""
        function replaySample() {}
    }
    QtObject {
        id: agents
        property var state: ({})
        property bool busy: false
    }
    Main { id: main; controller: office; panel: agents; showLive: false }
    TestCase {
        name: "Switcher"
        when: windowShown
        function test_switchingLocksDuringRun() {
            tryVerify(() => findChild(main.contentItem, "tab1") !== null)
            let sessions = findChild(main.contentItem, "tab0"), live = findChild(main.contentItem, "tab1")
            live.clicked()
            verify(main.showLive)
            verify(sessions.enabled)
            agents.busy = true
            verify(!sessions.enabled)
            verify(live.enabled)
            agents.busy = false
            sessions.clicked()
            verify(!main.showLive)
        }
    }
}
