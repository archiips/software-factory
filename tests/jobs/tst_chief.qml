import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: root
    width: 920
    height: 600
    Component { id: screen; Jobs { width: 920; height: 600; focus: true } }
    TestCase {
        name: "Chief"
        when: windowShown
        property var page: null
        readonly property var plan: page?.state.plan ?? ({})
        function init() {
            page = createTemporaryObject(screen, root, { jobs: workshop.freshJobs("0") })
            tryVerify(() => page.state.people !== undefined)
            press("chief")
            tryVerify(() => part("wish")?.writing)
        }
        function part(name) { return findChild(page, name) }
        function type(text) { for (const letter of text) keyClick(letter) }
        function press(name) {
            tryVerify(() => part(name)?.visible && part(name).enabled, 5000, name)
            for (let item = part(name); item && item !== page; item = item.parent)
                if (isPolishScheduled(item))
                    waitForItemPolished(item)
            mouseClick(part(name))
        }
        function test_nothingRunsUntilYouAddIt() {
            verify(!part("suggest").enabled)
            type("write a note and add up the prices")
            press("suggest")
            tryVerify(() => part("drafts")?.count === 2, 8000)
            compare(page.state.jobs.length, 0)
            compare(part("name").text, "Write a note")
            part("name").forceActiveFocus()
            part("name").selectAll()
            type("hello")
            tryVerify(() => plan.jobs[0].title === "hello")
            verify(part("name").activeFocus)
            mouseClick(part("agentCleo"))
            part("files").forceActiveFocus()
            part("files").selectAll()
            type("../x")
            tryVerify(() => plan.jobs[0].flaw !== "")
            verify(!part("approve").enabled)
            compare(part("about0").text, "Use file names inside the project, like notes/plan.md.")
            compare(part("files").text, "../x")
            part("files").selectAll()
            type("a.md, b.md")
            compare(part("files").text, "a.md, b.md")
            tryVerify(() => part("approve").enabled)
            compare(part("approve").text, "Add 2 jobs")
            press("approve")
            tryVerify(() => !page.talking)
            compare(page.state.jobs.map(job => job.title), ["hello", "Add up the prices"])
            compare(page.state.jobs[0].paths, ["a.md", "b.md"])
            compare(page.state.jobs[0].owner, "Cleo")
            compare(page.state.running, 0)
            verify(part("jobs").activeFocus)
        }
        function test_limitsHold() {
            type("write a note")
            keyClick(Qt.Key_Return)
            tryVerify(() => part("drafts")?.count === 1, 8000)
            verify(!part("outcome").visible)
            part("limits").forceActiveFocus()
            type("notes")
            tryVerify(() => plan.jobs[0].flaw.includes("outside"))
            verify(!part("approve").enabled)
            part("limits").clear()
            type("n")
            keyClick(Qt.Key_Backspace)
            tryVerify(() => part("approve").enabled)
        }
        function test_shapeThePlan() {
            type("one, two, three")
            keyClick(Qt.Key_Return)
            tryVerify(() => part("drafts")?.count === 3, 8000)
            part("drafts").forceActiveFocus()
            keyClick(Qt.Key_Down)
            compare(part("name").text, "Two")
            press("remove")
            tryCompare(part("drafts"), "count", 2)
            compare(part("name").text, "Three")
            press("another")
            tryCompare(part("drafts"), "count", 3)
            tryVerify(() => plan.jobs.length === 3 && plan.jobs[2].flaw !== "")
            verify(!part("approve").enabled)
            press("back")
            verify(!page.talking)
            compare(page.state.jobs.length, 0)
            press("chief")
            tryVerify(() => part("drafts")?.count === 3)
            press("over")
            tryVerify(() => part("wish") !== null)
            compare(part("wish").text, "one, two, three")
        }
        function test_everyClaimOpensItsJob() {
            page.jobs.add({ title: "Prices", owner: "Ada", paths: ["prices.py"] })
            page.jobs.add({ title: "Note", owner: "Bo", paths: ["note.md"] })
            page.jobs.start()
            tryVerify(() => page.state.jobs?.length === 2 && page.state.jobs.every(job => ["broken", "done"].includes(job.standing)), 20000)
            press("report")
            tryVerify(() => part("claims")?.count === 2, 8000)
            compare(part("gaps").text, "")
            press("claim1")
            verify(!page.talking)
            compare(page.job.title, "Prices")
        }
        function test_escapeLeaves() {
            keyClick(Qt.Key_Escape)
            verify(!page.talking)
            verify(part("jobs").activeFocus)
        }
    }
}
