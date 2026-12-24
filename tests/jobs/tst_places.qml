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
            tryVerify(() => page.state.people !== undefined, 30000)
        }
        function pick(index) {
            press("place")
            tryVerify(() => part("projects").opened, 30000)
            for (let i = 0; i < 3; i++)
                keyClick(Qt.Key_Up)
            for (let i = 0; i < index; i++)
                keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            tryVerify(() => !part("projects").visible, 30000)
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
        function test_workInYourOwnProject() {
            open(true)
            compare(part("projectName").text, "Practice")
            verify(part("try").visible)
            pick(1)
            tryCompare(part("projectName"), "text", "Shop", 30000)
            verify(!part("try").visible)
            press("first")
            tryVerify(() => part("wish")?.writing, 30000)
            part("wish").text = "Write hours.md"
            press("single")
            tryVerify(() => part("drafts")?.count === 1, 30000)
            verify(part("ruled").text.startsWith("Checked against the Shop rules"))
            press("approve")
            tryVerify(() => page.rows.length === 1 && !page.adding, 30000)
            settle()
            compare(part("status").text, "Done, tests not run")
            compare(page.needy.length, 0)
            for (const rule of page.job.proof) {
                const label = part("result" + rule.rule), box = part("check" + rule.rule)
                const name = part("title" + rule.rule)
                verify(name.mapToItem(box, name.width, 0).x < label.mapToItem(box, 0, 0).x, name.text)
            }
            pick(0)
            tryCompare(part("projectName"), "text", "Practice", 30000)
            tryCompare(part("jobs"), "count", 0, 30000)
        }
        function test_rulesComeFirst() {
            open(false)
            pick(1)
            tryVerify(() => part("ruling").visible, 30000)
            verify(!part("first").visible)
            press("ruling")
            compare(wanted.signalArguments[0][0], "shop")
        }
        function test_addYourOwn() {
            open(true)
            pick(2)
            tryCompare(wanted, "count", 1, 30000)
            compare(wanted.signalArguments[0][0], "")
            compare(part("projectName").text, "Practice")
        }
        function test_switchWhileWriting() {
            open(true)
            press("first")
            tryVerify(() => part("wish")?.writing, 30000)
            part("wish").text = "Write a card"
            const tag = findChild(part("compose"), "place"), menu = findChild(part("compose"), "projects")
            mouseClick(tag)
            tryVerify(() => menu.opened, 30000)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            tryVerify(() => page.project.name === "Shop" && !page.jobs.busy, 30000)
            compare(part("wish").text, "Write a card")
            verify(part("suggest").enabled)
        }
    }
    QtObject {
        id: office
        property var calls: []
        property bool busy: false
        property var state: ({ people: ["Ada"], jobs: [], waiting: 1, makers: [{ id: "codex", name: "Codex", company: "OpenAI" }], project: { id: "shop", name: "Shop", real: true, ruled: true, maker: "" } })
        function look() {}
        function hire(id) { calls.push("hire " + id) }
        function start() { calls.push("start") }
    }
    TestCase {
        name: "Hiring"
        when: windowShown
        function test_realWorkAsksFirst() {
            const page = createTemporaryObject(screen, root, { jobs: office })
            page.go("start")
            verify(page.hiring)
            compare(office.calls, [])
            findChild(page, "decline").clicked()
            verify(!page.hiring)
            compare(office.calls, [])
            page.go("start")
            findChild(page, "agree").clicked()
            compare(office.calls, ["hire codex", "start"])
            verify(!page.hiring && page.wanted === "")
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
            tryVerify(() => page.state.people !== undefined, 30000)
            jobs.choose("shop")
            tryVerify(() => page.project.name === "Shop", 30000)
            verify(!page.project.ruled)
            page.rulesWanted("shop")
            compare(window.view, "rules")
            const rules = window.rules
            compare(rules.state.project, "shop")
            rules.set(2, 1)
            rules.save("Start")
            compare(window.view, "jobs")
            tryVerify(() => page.project.ruled, 30000)
            compare(page.project.name, "Shop")
            window.view = "rules"
            rules.set(4, 1)
            rules.save("Again")
            compare(window.view, "rules")
        }
    }
}
