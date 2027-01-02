import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: root
    width: 1060
    height: 820
    QtObject {
        id: crew
        property bool busy: false
        property var state: ({})
        property var calls: []
        function unfold(id) { calls.push("unfold " + id) }
        function redo(id, words) { calls.push("redo " + id + " " + words) }
        function merge(link) { calls.push("merge " + link) }
        function check(id) { calls.push("check " + id) }
    }
    Look { id: page; anchors.fill: parent; jobs: crew }
    SignalSpy { id: closed; target: page; signalName: "closed" }
    TestCase {
        name: "Look"
        when: windowShown
        readonly property var base: ({ id: 7, title: "Show the longest book", maker: "Codex", phase: 3, ending: 1, standing: "asking", link: "", folder: "/x", tried: { result: 0, items: [{ title: "The longest book is shown", result: 0, note: "", printed: "Middlemarch", picture: "" }] }, proof: [{ rule: 1, check: 4, judged: true, parts: [{ text: "An empty list shows nothing", result: 3, note: "Hard to tell" }] }] })
        readonly property var files: [{ file: "src/server.js", added: 1, removed: 1, lines: [{ kind: " ", at: 1, text: "a" }, { kind: "-", at: 2, text: "old()" }, { kind: "+", at: 2, text: "  fresh()" }, { kind: "~", at: 0, text: "" }] }, { file: ".env", guarded: true, added: 2, removed: 0, lines: [] }, { file: "logo.png", unreadable: true, made: true, added: 0, removed: 0, lines: [] }]
        function show(job, more) {
            crew.state = Object.assign({ project: { id: "shop", name: "Shop" }, jobs: [Object.assign({}, base, job)], opened: { job: 7, known: true, files }, github: {} }, more)
            page.open(7)
            waitForRendering(page)
        }
        function part(name) { return findChild(page, name) }
        function init() { crew.calls = []; crew.busy = false; closed.clear() }
        function cleanup() { page.showing = -1; page.pointed = "" }
        function test_aLineCarriesItsPlace() {
            show({})
            compare(crew.calls, ["unfold 7"])
            compare(part("count").text, "3 files changed")
            page.showing = 0
            tryVerify(() => part("line2") !== null)
            part("line3").choose()
            compare(part("changes").asked, -1)
            mouseClick(part("line2"), 200, 10)
            tryVerify(() => part("pleaWords") !== null)
            verify(part("pleaWords").activeFocus)
            verify(!part("pleaSend").enabled)
            part("pleaWords").text = "Call it newest"
            part("pleaSend").clicked()
            compare(crew.calls[1], "redo 7 In line 2 of src/server.js (fresh()): Call it newest")
            compare(closed.count, 1)
        }
        function test_escapeBacksOutOneStepAtATime() {
            show({})
            page.showing = 0
            tryVerify(() => part("line1") !== null)
            part("line1").choose()
            tryVerify(() => part("pleaWords")?.activeFocus)
            keyClick(Qt.Key_Escape)
            compare(part("changes").asked, -1)
            compare(page.showing, 0)
            keyClick(Qt.Key_Escape)
            compare(page.showing, -1)
            compare(closed.count, 0)
        }
        function test_aTestCarriesItsName() {
            show({})
            verify(!part("shots").visible && part("print").visible)
            mouseClick(part("test1"))
            tryVerify(() => part("pleaWords") !== null)
            part("pleaWords").text = "Say none yet"
            keyClick(Qt.Key_Return)
            compare(crew.calls[1], "redo 7 About \"An empty list shows nothing\": Say none yet")
        }
        function test_clickingBesideThePanelClosesIt() {
            show({})
            page.showing = 0
            tryVerify(() => part("card") !== null)
            waitForRendering(page)
            mouseClick(part("where"))
            compare(page.showing, 0)
            mouseClick(page, 30, 400)
            compare(page.showing, -1)
        }
        function test_secretsAndPicturesHaveNoLines() {
            show({})
            page.showing = 1
            tryVerify(() => part("unseen") !== null)
            verify(part("unseen").text.includes("stay hidden"))
            page.showing = -1
            page.showing = 2
            verify(part("unseen").text.includes("isn't a text file"))
        }
        function test_onlySafeWorkMerges() {
            show({ ending: 7, link: "x/7" }, { github: { safe: [], advice: { "x/7": "Look closely. This changes sign-in." } } })
            verify(!part("lookMerge").visible && part("lookGitHub").visible && part("lookAsk").visible)
            compare(part("lookStatus").text, "Look closely. This changes sign-in.")
            show({ ending: 7, link: "x/7" }, { github: { safe: ["x/7"], advice: { "x/7": "Safe to merge." } } })
            crew.calls = []
            part("lookMerge").clicked()
            compare(crew.calls, ["merge x/7"])
        }
        function test_untriedWorkSaysSo() {
            show({ tried: {} })
            verify(part("untried").visible && !part("print").visible && !part("shots").visible)
        }
        function test_finishedWorkCannotBeChangedHere() {
            show({ ending: 5 })
            page.showing = 0
            tryVerify(() => part("line2") !== null)
            part("line2").choose()
            compare(part("changes").asked, -1)
            verify(!part("edit").visible)
        }
        function test_comingBackChecksAgain() {
            show({})
            crew.calls = []
            page.returned()
            compare(crew.calls, [])
            page.touched = true
            page.returned()
            compare(crew.calls, ["check 7", "unfold 7"])
        }
    }
}
