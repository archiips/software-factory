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
        function check(id) { calls.push("check " + id) }
        function redo(id) { calls.push("redo " + id) }
    }
    Component { id: planner; Compose { width: 920; height: 600; focus: true } }
    QtObject {
        id: chief
        property var amended: []
        property var approved: []
        property bool busy: false
        readonly property var tidy: ({ title: "Fix sign in", goal: "One. ".repeat(80), owner: "Ada", paths: ["frontend/signin.html", "frontend/signup.html", "frontend/index.html", "frontend/script.js", "backend/auth.py"], expects: ["a", "b", "c", "d", "e", "f", "g", "h", "i"], bug: true, model: "sol", effort: "medium", why: "Enough for this.", flaw: "", behind: "" })
        property var state: ({ people: ["Ada", "Bo"], jobs: [], projects: [], models: [{ id: "sol", name: "Sol", about: "", efforts: ["low", "medium", "xhigh"] }, { id: "luna", name: "Luna", about: "", efforts: ["low"] }], project: { id: "shop", name: "Shop", real: true, ruled: true, maker: "Codex" }, plan: { goal: "Fix it", number: 1, outcome: "It works.", bounds: "", limits: [], rules: [], own: false, jobs: [tidy] } })
        function amend(jobs, room) { amended = jobs }
        function approve(jobs, room, go) { approved = jobs }
    }
    TestCase {
        name: "Choices"
        when: windowShown
        function test_chiefsChoiceIsShownAndKept() {
            const page = createTemporaryObject(planner, root, { jobs: chief })
            const part = name => findChild(page, name)
            tryVerify(() => part("engine") !== null)
            compare(part("engine").text, "Sol")
            compare(part("effort").text, "Medium")
            compare(part("why").text, "Enough for this.")
            verify(part("why").visible)
            wait(50)
            compare(part("files").cursorPosition, 0)
            compare(part("goal").flick.contentY, 0)
            compare(part("expects").flick.contentY, 0)
            part("approve").clicked()
            compare(chief.approved[0].model, "sol")
            compare(chief.approved[0].effort, "medium")
            part("tune").clicked()
            part("effortxhigh").clicked()
            verify(!part("why").visible)
            page.save()
            compare(chief.amended[0].model, "sol")
            compare(chief.amended[0].effort, "xhigh")
            part("modelluna").clicked()
            page.save()
            compare(chief.amended[0].model, "luna")
            compare(chief.amended[0].effort, "low")
            page.another()
            compare(part("engine").text, "Not picked, so Codex uses its default")
        }
    }
    TestCase {
        name: "Waiting"
        when: windowShown
        function test_stoppedJobOffersAWayOn() {
            const old = office.state
            office.calls = []
            office.state = Object.assign({}, old, { waiting: 0, project: Object.assign({}, old.project, { maker: "Codex" }), jobs: [{ id: 7, title: "Sign in", goal: "", owner: "Ada", project: "Shop", phase: 3, ending: 2, standing: "failed", maker: "Codex", model: "", effort: "", paths: [], strays: [], proof: [], log: [], contributors: [], expects: [], steps: [], story: [{ who: "Ada", event: "said: Tests need packages." }, { who: "Ada", event: "failed" }] }] })
            const page = createTemporaryObject(screen, root, { jobs: office })
            compare(findChild(page, "note").text, "Ada: Tests need packages.")
            verify(findChild(page, "reason").text.includes("have it checked"))
            verify(findChild(page, "trust").visible && findChild(page, "retry").visible)
            findChild(page, "trust").clicked()
            findChild(page, "retry").clicked()
            compare(office.calls, ["check 7", "redo 7"])
            office.calls = []
            office.state = old
        }
        function test_planIsEasyToFind() {
            const old = office.state
            office.state = Object.assign({}, old, { waiting: 0, project: Object.assign({}, old.project, { maker: "Codex" }), jobs: [{ id: 1, title: "Old", owner: "Ada", phase: 3, ending: 5, paths: [], findings: [], events: [], contributors: [], expects: [] }], plan: { own: false, jobs: [{ title: "New" }] } })
            const page = createTemporaryObject(screen, root, { jobs: office })
            verify(findChild(page, "news").text.includes("Chief's plan is ready"))
            verify(!findChild(page, "news").text.includes("All done"))
            verify(findChild(page, "plan").visible && findChild(page, "plan").primary)
            verify(!findChild(page, "add").visible)
            office.state = Object.assign({}, office.state, { plan: { thinking: true } })
            compare(findChild(page, "news").text, "Chief is making a plan.")
            office.state = Object.assign({}, office.state, { plan: {} })
            verify(!findChild(page, "plan").visible && findChild(page, "add").visible)
            office.state = old
        }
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
