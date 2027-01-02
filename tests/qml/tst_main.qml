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
        property int tours: 0
        function keepSeats(seats) {}
        function finishTour() { tours++ }
    }
    QtObject {
        id: agents
        property var state: ({})
        property bool busy: false
    }
    Main { id: main; controller: office; panel: agents; jobs: QtObject { property var state: ({}); property bool busy: false; function look() {} } rules: QtObject { property var state: ({projects: [], rules: []}) } view: "list" }
    TestCase {
        name: "Switcher"
        when: windowShown
        function test_stillnessIsRespected() {
            const room = part("room"), tour = part("tour")
            verify(room.motion && tour.motion)
            main.still = true
            verify(!room.motion && !tour.motion)
            main.still = false
            verify(room.motion && tour.motion)
        }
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
        function part(name) { return findChild(main.contentItem, name) }
        function begin() {
            main.requestActivate()
            tryVerify(() => main.active && part("goLive") !== null)
            main.view = "office"
            part("help").clicked()
            verify(part("tour").shown)
        }
        function test_tourVisitsEveryPlace() {
            begin()
            const tour = part("tour"), views = [], seen = office.tours
            while (tour.shown) {
                const card = part("tourCard"), spot = tour.spot
                views.push(main.view)
                verify(part("tourNext").activeFocus, "step " + tour.at + " focus on " + main.activeFocusItem)
                if (isPolishScheduled(card))
                    waitForItemPolished(card)
                verify(card.x >= 0 && card.y >= 0 && card.x + card.width <= tour.width && card.y + card.height <= tour.height, "step " + tour.at)
                compare(tour.pointing, tour.at > 0 && !tour.last)
                if (tour.pointing)
                    verify(card.y + card.height <= spot.y || card.y >= spot.y + spot.height, "step " + tour.at)
                keyClick(Qt.Key_Return)
            }
            compare(views, ["office", "office", "list", "jobs", "rules", "office"])
            compare(main.view, "jobs")
            compare(office.tours, seen + 1)
        }
        function test_topButtonsDontOverlap() {
            main.view = "office"
            const row = part("controls"), help = part("help"), look = part("appearance")
            if (isPolishScheduled(row))
                waitForItemPolished(row)
            verify(row.width > 0 && row.x + row.width <= help.x)
            verify(help.x + help.width <= look.x)
        }
        function test_tourCanBeLeft() {
            const seen = office.tours
            begin()
            keyClick(Qt.Key_Right)
            keyClick(Qt.Key_Right)
            compare(main.view, "list")
            keyClick(Qt.Key_Left)
            compare(main.view, "office")
            keyClick(Qt.Key_Tab)
            verify(part("tourSkip").activeFocus)
            keyClick(Qt.Key_Tab)
            verify(part("tourNext").activeFocus)
            keyClick(Qt.Key_Escape)
            verify(!part("tour").shown)
            compare(main.view, "office")
            compare(office.tours, seen + 1)
            begin()
            mouseClick(part("tourSkip"))
            verify(!part("tour").shown)
        }
        function test_switchingLocksDuringRun() {
            tryVerify(() => findChild(main.contentItem, "goLive") !== null)
            let sessions = findChild(main.contentItem, "tab1"), room = findChild(main.contentItem, "tab0"), live = findChild(main.contentItem, "goLive")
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
