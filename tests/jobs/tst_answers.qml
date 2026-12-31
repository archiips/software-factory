import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: root
    width: 920
    height: 600
    Component { id: screen; Jobs { width: 920; height: 600; focus: true } }
    Component { id: spy; SignalSpy {} }
    TestCase {
        id: suite
        name: "Answers"
        when: windowShown
        property var page: null
        function open(pause) {
            page = createTemporaryObject(screen, root, { jobs: workshop.freshJobs(pause) })
            tryVerify(() => page.state.people !== undefined, 60000)
        }
        function part(name) { return findChild(page, name) }
        function press(name) {
            const pill = part(name)
            verify(pill !== null, name)
            tryVerify(() => pill.visible && pill.enabled, 30000, name)
            for (let item = pill; item && item !== page; item = item.parent)
                if (isPolishScheduled(item))
                    waitForItemPolished(item)
            for (let item = pill.parent; item && item !== page; item = item.parent)
                if (item.reveal)
                    item.reveal(pill)
            mouseClick(pill)
        }
        function settle() { tryVerify(() => page.state.running === 0 && page.state.waiting === 0 && page.state.checking === 0 && !page.jobs.busy, 60000) }
        function test_youHaveTheLastWord() {
            open("0")
            page.jobs.add({ title: "Prices", owner: "Ada", paths: ["prices.py"] })
            tryCompare(part("jobs"), "count", 1, 60000)
            press("begin")
            settle()
            verify(part("honest").visible)
            press("disagree0.0")
            tryCompare(part("status"), "text", "Done and checked", 60000)
            verify(part("said0.0").text.startsWith("You disagreed with "))
            compare(part("disagree0.0").text, "Change my answer")
            press("disagree0.0")
            tryCompare(part("status"), "text", "Broke a rule", 60000)
        }
        function test_aRuleYouKeepRefusingIsPointedOut() {
            open("0")
            const wanted = createTemporaryObject(spy, root, { target: page, signalName: "rulesWanted" })
            for (const id of [1, 2, 3]) {
                page.jobs.add({ title: "Prices", owner: "Ada", paths: [id + "/prices.py"] })
                tryCompare(part("jobs"), "count", id, 60000)
                page.jobs.start()
                tryVerify(() => page.state.jobs.find(job => job.id === id)?.standing === "broken", 60000)
                page.chosen = id
                verify(!part("rethink0")?.visible)
                press("disagree0.0")
                tryVerify(() => page.state.jobs.find(job => job.id === id).standing === "done", 60000)
            }
            compare(part("doubt0").text, "You've disagreed with this rule in 3 jobs.")
            press("rethink0")
            compare(wanted.count, 1)
        }
        function test_checklistIsTickedOffHere() {
            open("0")
            const rules = workshop.practiceRules()
            rules.select("sample-practice")
            rules.set(0, 3)
            rules.check(0, 1)
            rules.steps([{ action: "Read it aloud", expected: "It sounds right" }])
            rules.save("Mine to judge")
            page.jobs.add({ title: "Note", owner: "Ada", paths: ["note.md"] })
            tryCompare(part("jobs"), "count", 1, 60000)
            press("begin")
            settle()
            compare(part("status").text, "Waiting for your checklist")
            press("no0.0")
            tryCompare(part("status"), "text", "Broke a rule", 60000)
            press("yes0.0")
            tryCompare(part("status"), "text", "Done and checked", 60000)
        }
        function test_tabbingScrollsToTheButtons() {
            open("0")
            page.jobs.add({ title: "Prices", goal: "Total", owner: "Ada", paths: ["prices.py"], expects: ["a", "b", "c", "it feels good"] })
            tryCompare(part("jobs"), "count", 1, 60000)
            press("begin")
            settle()
            const scroll = part("cardScroll"), link = part("disagree4.2")
            compare(scroll.contentY, 0)
            verify(link.mapToItem(scroll, 0, 0).y > scroll.height)
            link.forceActiveFocus()
            verify(scroll.contentY > 0)
            verify(link.mapToItem(scroll, 0, 0).y + link.height <= scroll.height)
        }
    }
}
