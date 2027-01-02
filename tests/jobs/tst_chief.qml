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
            tryVerify(() => page.state.people !== undefined, 60000)
            press("first")
            tryVerify(() => part("wish")?.writing, 60000)
        }
        function part(name) { return findChild(page, name) }
        function type(text) { for (const letter of text) keyClick(letter) }
        function press(name) {
            tryVerify(() => part(name)?.visible && part(name).enabled, 30000, name)
            for (let item = part(name); item && item !== page; item = item.parent)
                if (isPolishScheduled(item))
                    waitForItemPolished(item)
            mouseClick(part(name))
        }
        function test_filesShowWhatYouMean() {
            compare(part("clips").visible, false)
            page.jobs.attach([Qt.resolvedUrl("../../src/desktop/art/studio/1.png"), Qt.resolvedUrl("tst_chief.qml"), Qt.resolvedUrl("nowhere.png")])
            tryVerify(() => page.state.clips.length === 2 && page.state.clips.every(clip => !clip.busy), 60000)
            verify(part("clips").visible)
            verify(part("refused").text.includes("nowhere.png"))
            type("make it like this")
            verify(part("suggest").enabled)
            press("unclip0")
            tryVerify(() => page.state.clips.length === 1, 10000)
            press("suggest")
            tryVerify(() => part("drafts")?.count === 1, 30000)
            press("later")
            tryVerify(() => !page.adding && page.state.clips.length === 0, 60000)
        }
        function test_nothingRunsUntilYouAddIt() {
            verify(!part("suggest").enabled)
            type("write a note and add up the prices")
            press("suggest")
            tryVerify(() => part("drafts")?.count === 2, 30000)
            compare(page.state.jobs.length, 0)
            compare(part("name").text, "Write a note")
            part("name").forceActiveFocus()
            part("name").selectAll()
            type("hello")
            tryVerify(() => plan.jobs[0].title === "hello", 60000)
            verify(part("name").activeFocus)
            part("files").forceActiveFocus()
            part("files").selectAll()
            type("../x")
            tryVerify(() => plan.jobs[0].flaw !== "", 60000)
            verify(!part("approve").enabled)
            compare(part("about0").text, "Use file names inside the project, like notes/plan.md.")
            compare(part("files").text, "../x")
            part("files").selectAll()
            type("a.md, b.md")
            compare(part("files").text, "a.md, b.md")
            tryVerify(() => part("approve").enabled, 60000)
            compare(part("approve").text, "Start 2 jobs")
            press("later")
            tryVerify(() => !page.adding, 60000)
            compare(page.state.jobs.map(job => job.title), ["hello", "Add up the prices"])
            compare(page.state.jobs[0].paths, ["a.md", "b.md"])
            verify(page.state.people.includes(page.state.jobs[0].owner))
            compare(page.state.running, 0)
            verify(part("jobs").activeFocus)
        }
        function test_correctTheSentence() {
            type("write a note")
            keyClick(Qt.Key_Return)
            tryVerify(() => part("drafts")?.count === 1, 30000)
            press("wrong")
            verify(part("meant").activeFocus)
            type("write a poem and write a song")
            keyClick(Qt.Key_Return)
            tryVerify(() => part("drafts").count === 2, 30000)
            verify(!part("meant").visible && part("meant").text === "")
            compare(plan.goal, "write a note")
            compare(plan.jobs.map(job => job.title), ["Write a poem", "Write a song"])
            press("wrong")
            press("leave")
            verify(!part("meant").visible)
            compare(part("drafts").count, 2)
        }
        function test_limitsHold() {
            type("write a note")
            keyClick(Qt.Key_Return)
            tryVerify(() => part("drafts")?.count === 1, 30000)
            compare(part("outcome").text, "Write a note, as one piece of work.")
            verify(!part("limits").visible)
            part("compose").narrow = true
            part("limits").forceActiveFocus()
            type("notes")
            tryVerify(() => plan.jobs[0].flaw.includes("outside"), 60000)
            verify(!part("approve").enabled)
            part("limits").clear()
            type("n")
            keyClick(Qt.Key_Backspace)
            tryVerify(() => part("approve").enabled, 60000)
        }
        function test_shapeThePlan() {
            type("one, two, three")
            keyClick(Qt.Key_Return)
            tryVerify(() => part("drafts")?.count === 3, 30000)
            part("drafts").forceActiveFocus()
            keyClick(Qt.Key_Down)
            compare(part("name").text, "Two")
            press("remove")
            tryCompare(part("drafts"), "count", 2, 60000)
            compare(part("name").text, "Three")
            press("another")
            tryCompare(part("drafts"), "count", 3, 60000)
            tryVerify(() => plan.jobs.length === 3 && plan.jobs[2].flaw !== "", 60000)
            verify(!part("approve").enabled)
            press("back")
            verify(!page.adding)
            compare(page.state.jobs.length, 0)
            press("first")
            tryVerify(() => part("drafts")?.count === 3, 60000)
            press("over")
            tryVerify(() => part("wish") !== null, 60000)
            compare(part("wish").text, "one, two, three")
        }
        function test_everyClaimOpensItsJob() {
            page.jobs.add({ title: "Prices", owner: "Ada", paths: ["prices.py"] })
            page.jobs.add({ title: "Note", owner: "Bo", paths: ["note.md"] })
            page.jobs.start()
            tryVerify(() => page.state.jobs?.length === 2 && page.state.jobs.every(job => ["broken", "done"].includes(job.standing)), 60000)
            keyClick(Qt.Key_Escape)
            press("report")
            tryVerify(() => part("claims")?.count === 2, 30000)
            compare(part("gaps").text, "")
            press("claim1")
            verify(!page.asking)
            compare(page.job.title, "Prices")
        }
        function test_oneJobStraightThrough() {
            verify(part("example").visible)
            press("example")
            compare(part("wish").text, part("compose").example)
            verify(!part("example").visible)
            part("wish").text = "Write a thank you card"
            press("single")
            tryVerify(() => part("drafts")?.count === 1, 60000)
            compare(part("heading").text, "Check the plan.")
            compare(part("name").text, "Write a thank you card")
            verify(!part("ruled").text.includes("Chief"))
            compare(part("files").text, "thank-you-card.md")
            part("expects").text = "It opens\n\nIt reads well"
            mouseClick(part("bug"))
            compare(part("approve").text, "Start this job")
            tryVerify(() => plan.jobs[0].bug && plan.jobs[0].expects.length === 2, 60000)
            press("approve")
            tryVerify(() => !page.adding, 60000)
            tryVerify(() => page.job?.phase === 3, 60000)
            compare(page.job.expects, ["It opens", "It reads well"])
            compare(page.job.story[0].who, "You")
        }
        function test_narrowBeforeAsking() {
            type("write a note")
            verify(!part("room").visible)
            press("narrow")
            verify(part("room").activeFocus)
            type("posts")
            press("suggest")
            tryVerify(() => part("drafts")?.count === 1, 30000)
            verify(part("limits").visible)
            compare(part("files").text, "posts/note.md")
        }
        function test_escapeLeaves() {
            keyClick(Qt.Key_Escape)
            verify(!page.adding)
            verify(part("jobs").activeFocus)
        }
    }
}
