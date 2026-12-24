import QtQuick
import QtTest
import "../../src/desktop"

Item {
    QtObject {
        id: office
        property var sessions: ListModel {}
        property var events: ListModel {}
        property bool busy: false
        property string notice: ""
        property var verdicts: ({})
        property var seats: ({})
        function replaySample() {}
        function keepSeats(seats) {}
    }
    QtObject {
        id: agents
        property var state: ({})
        property bool busy: false
    }
    QtObject {
        id: trial
        property var state: ({stage: "intro"})
        property var sessions: ListModel {}
        property var events: ListModel {}
        property string home: ""
        function leave() {}
    }
    Main { id: main; controller: office; panel: agents; arena: trial; jobs: QtObject { property var state: ({}); property bool busy: false; function open() {} } rules: QtObject { property var state: ({projects: [], rules: []}) } view: "list" }
    TestCase {
        name: "Switcher"
        when: windowShown
        function test_appearance() {
            let toggle = findChild(main.contentItem, "appearance")
            let before = main.darkMode
            let previousColor = toggle.contentItem.color.toString()
            toggle.clicked()
            compare(main.darkMode, !before)
            verify(toggle.contentItem.color.toString() !== previousColor)
            compare(toggle.text, main.darkMode ? "Light mode" : "Dark mode")
            toggle.clicked()
            compare(toggle.contentItem.color.toString(), previousColor)
        }
        function test_switchingLocksDuringRun() {
            tryVerify(() => findChild(main.contentItem, "tab5") !== null)
            let sessions = findChild(main.contentItem, "tab0"), room = findChild(main.contentItem, "tab1"), live = findChild(main.contentItem, "tab5")
            room.clicked()
            compare(main.view, "office")
            verify(findChild(main.contentItem, "room").visible)
            main.requestActivate()
            tryVerify(() => main.active)
            tryVerify(() => findChild(main.contentItem, "room").activeFocus, 500, "focus is on " + main.activeFocusItem)
            sessions.clicked()
            tryVerify(() => findChild(main.contentItem, "roster").activeFocus, 500, "focus is on " + main.activeFocusItem)
            live.clicked()
            compare(main.view, "live")
            verify(sessions.enabled)
            agents.busy = true
            verify(!sessions.enabled)
            verify(!room.enabled)
            verify(live.enabled)
            agents.busy = false
            sessions.clicked()
            compare(main.view, "list")
        }
    }
}
