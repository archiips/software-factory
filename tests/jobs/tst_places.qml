import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: root
    width: 920
    height: 600
    Component { id: screen; Jobs { width: 920; height: 600; focus: true } }
    TestCase {
        id: suite
        name: "Places"
        when: windowShown
        property var page: null
        SignalSpy { id: wanted; signalName: "rulesWanted" }
        function open(ruled) {
            page = createTemporaryObject(screen, root, { jobs: workshop.projectJobs(ruled) })
            wanted.target = page
            wanted.clear()
            tryVerify(() => page.state.people !== undefined)
        }
        function pick(index) {
            press("place")
            tryVerify(() => part("projects").opened)
            for (let i = 0; i < 3; i++)
                keyClick(Qt.Key_Up)
            for (let i = 0; i < index; i++)
                keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            tryVerify(() => !part("projects").visible)
        }
        function part(name) { return findChild(page, name) }
        function press(name) {
            const pill = part(name)
            verify(pill !== null, name)
            tryVerify(() => pill.visible && pill.enabled, 5000, name)
            for (let item = pill; item && item !== page; item = item.parent)
                if (isPolishScheduled(item))
                    waitForItemPolished(item)
            for (let item = pill.parent; item && item !== page; item = item.parent)
                if (item.reveal)
                    item.reveal(pill)
            mouseClick(pill)
        }
        function settle() { tryVerify(() => page.state.running === 0 && page.state.waiting === 0 && page.state.checking === 0 && !page.jobs.busy, 20000) }
        function test_workInYourOwnProject() {
            open(true)
            compare(part("projectName").text, "Practice")
            verify(part("try").visible)
            pick(1)
            tryCompare(part("projectName"), "text", "Shop")
            verify(!part("try").visible)
            press("first")
            tryVerify(() => part("wish")?.writing)
            part("wish").text = "Write hours.md"
            press("single")
            tryVerify(() => part("drafts")?.count === 1)
            verify(part("ruled").text.startsWith("Checked against the Shop rules"))
            press("approve")
            tryVerify(() => page.rows.length === 1 && !page.adding)
            settle()
            compare(part("status").text, "Done, tests not run")
            compare(page.needy.length, 0)
            for (const rule of page.job.proof) {
                const label = part("result" + rule.rule), box = part("check" + rule.rule)
                const name = part("title" + rule.rule)
                verify(name.mapToItem(box, name.width, 0).x < label.mapToItem(box, 0, 0).x, name.text)
            }
            pick(0)
            tryCompare(part("projectName"), "text", "Practice")
            tryCompare(part("jobs"), "count", 0)
        }
        function test_rulesComeFirst() {
            open(false)
            pick(1)
            tryVerify(() => part("ruling").visible)
            verify(!part("first").visible)
            press("ruling")
            compare(wanted.signalArguments[0][0], "shop")
        }
        function test_addYourOwn() {
            open(true)
            pick(2)
            tryCompare(wanted, "count", 1)
            compare(wanted.signalArguments[0][0], "")
            compare(part("projectName").text, "Practice")
        }
        function test_switchWhileWriting() {
            open(true)
            press("first")
            tryVerify(() => part("wish")?.writing)
            part("wish").text = "Write a card"
            const tag = findChild(part("compose"), "place"), menu = findChild(part("compose"), "projects")
            mouseClick(tag)
            tryVerify(() => menu.opened)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            tryVerify(() => page.project.name === "Shop" && !page.jobs.busy)
            compare(part("wish").text, "Write a card")
            verify(part("suggest").enabled)
        }
    }
    QtObject { id: agents; property var state: ({}); property bool busy: false }
    Component { id: shell; Main { view: "jobs" } }
    TestCase {
        name: "Setup"
        when: windowShown
        function part(from, name) { return findChild(from, name) }
        function test_rulesLeadBackToJobs() {
            const jobs = workshop.projectJobs(false), rulebook = workshop.projectRules()
            const window = createTemporaryObject(shell, root, { controller: workshop.freshOffice(), panel: agents, jobs: jobs, rules: rulebook })
            const page = part(window.contentItem, "practice")
            tryVerify(() => page.state.people !== undefined)
            jobs.choose("shop")
            tryVerify(() => page.project.name === "Shop")
            verify(!page.project.ruled)
            page.rulesWanted("shop")
            compare(window.view, "rules")
            const rules = window.rules
            compare(rules.state.project, "shop")
            rules.set(2, 1)
            rules.save("Start")
            compare(window.view, "jobs")
            tryVerify(() => page.project.ruled)
            compare(page.project.name, "Shop")
            window.view = "rules"
            rules.set(4, 1)
            rules.save("Again")
            compare(window.view, "rules")
        }
    }
}
