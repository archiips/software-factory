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
            tryVerify(() => page.state.people !== undefined, 60000)
        }
        function pick(index) {
            press("place")
            tryVerify(() => part("projects").opened, 60000)
            for (let i = 0; i < 3; i++)
                keyClick(Qt.Key_Up)
            for (let i = 0; i < index; i++)
                keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            tryVerify(() => !part("projects").visible, 60000)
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
            tryCompare(part("projectName"), "text", "Shop", 60000)
            verify(!part("try").visible)
            press("first")
            tryVerify(() => part("wish")?.writing, 60000)
            part("wish").text = "Write hours.md"
            press("single")
            tryVerify(() => part("drafts")?.count === 1, 60000)
            verify(part("ruled").text.startsWith("Checked against the Shop rules"))
            press("approve")
            tryVerify(() => page.rows.length === 1 && !page.adding, 60000)
            settle()
            compare(part("status").text, "Done, tests not run")
            compare(page.needy.length, 0)
            verify(!part("result" + page.job.proof.find(rule => rule.result === 0).rule))
            press("metRules")
            for (const rule of page.job.proof) {
                const label = part("result" + rule.rule), box = part("check" + rule.rule)
                const name = part("title" + rule.rule)
                verify(name.mapToItem(box, name.width, 0).x < label.mapToItem(box, 0, 0).x, name.text)
            }
            pick(0)
            tryCompare(part("projectName"), "text", "Practice", 60000)
            tryCompare(part("jobs"), "count", 0, 60000)
        }
        function test_rulesComeFirst() {
            open(false)
            pick(1)
            tryVerify(() => part("ruling").visible, 60000)
            verify(!part("first").visible)
            press("ruling")
            compare(wanted.signalArguments[0][0], "shop")
        }
        function test_addYourOwn() {
            open(true)
            pick(2)
            tryCompare(wanted, "count", 1, 60000)
            compare(wanted.signalArguments[0][0], "")
            compare(part("projectName").text, "Practice")
        }
        function test_switchWhileWriting() {
            open(true)
            press("first")
            tryVerify(() => part("wish")?.writing, 60000)
            part("wish").text = "Write a card"
            const tag = findChild(part("compose"), "place"), menu = findChild(part("compose"), "projects")
            mouseClick(tag)
            tryVerify(() => menu.opened, 60000)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            tryVerify(() => page.project.name === "Shop" && !page.jobs.busy, 60000)
            compare(part("wish").text, "Write a card")
            verify(part("suggest").enabled)
        }
    }
    QtObject {
        id: office
        property var calls: []
        property bool busy: false
        property var state: ({ people: ["Ada"], jobs: [], waiting: 1, makers: [{ id: "codex", name: "Codex", company: "OpenAI", allowed: false, fit: "ready", about: "" }, { id: "claude", name: "Claude Code", company: "Anthropic", allowed: false, fit: "ready", about: "" }], project: { id: "shop", name: "Shop", real: true, ruled: true, maker: "" } })
        function look() {}
        function hire(ids) { calls.push("hire " + ids.join("+")) }
        function shift(id, maker) { calls.push("shift " + id + " " + maker) }
        function resume(id) { calls.push("resume " + id) }
        function start() { calls.push("start") }
        function check(id) { calls.push("check " + id) }
        function explain(id, words) { calls.push("explain " + id + " " + words) }
        function mind(id) { calls.push("mind " + id) }
        function split(id) { calls.push("split " + id) }
        function rename(id, words) { calls.push("rename " + id + " " + words) }
        function redecide(id, answer) { calls.push("redecide " + id + " " + answer) }
        function unlearn(id) { calls.push("unlearn " + id) }
        function train(id) { calls.push("train " + id) }
        function redo(id, words) { calls.push(("redo " + id + " " + (words ?? "")).trim()) }
        function accept() { calls.push("accept") }
        function offer() { calls.push("offer") }
        function extend(reach) { calls.push("extend " + reach) }
        function send() { calls.push("send") }
        function trust(on) { calls.push("trust " + on) }
        function hold(on) { calls.push("hold " + on) }
        function greet() { calls.push("greet") }
        function renew(link) { calls.push("renew " + link) }
        function undo(id) { calls.push("undo " + id) }
        function merge(link) { calls.push("merge " + link) }
        function introduce() { calls.push("introduce") }
        function later() { calls.push("later") }
        function excuse(id) { calls.push("excuse " + id) }
    }
    Component { id: planner; Compose { width: 920; height: 600; focus: true } }
    QtObject {
        id: chief
        property var amended: []
        property var approved: []
        property bool busy: false
        readonly property var tidy: ({ title: "Fix sign in", maker: "codex", goal: "One. ".repeat(80), owner: "Ada", paths: ["frontend/signin.html", "frontend/signup.html", "frontend/index.html", "frontend/script.js", "backend/auth.py"], expects: ["a", "b", "c", "d", "e", "f", "g", "h", "i"], bug: true, model: "sol", effort: "medium", why: "Enough for this.", flaw: "", behind: "" })
        property var answers: []
        function decide(question, answer) { answers.push(question + " " + answer) }
        function recast() { answers.push("recast") }
        property var state: ({ people: ["Ada", "Bo"], jobs: [], projects: [], makers: [{ id: "codex", name: "Codex", company: "OpenAI", allowed: true, fit: "ready", about: "" }], models: [{ id: "sol", name: "Sol", about: "", efforts: ["low", "medium", "xhigh"] }, { id: "luna", name: "Luna", about: "", efforts: ["low"] }], project: { id: "shop", name: "Shop", real: true, ruled: true, maker: "Codex" }, plan: { goal: "Fix it", number: 1, outcome: "It works.", bounds: "", limits: [], rules: [], own: false, jobs: [tidy] } })
        function amend(jobs, room) { amended = jobs }
        function approve(jobs, room, go) { approved = jobs }
        property string meant: ""
        property int dismissals: 0
        function correct(text) { meant = text }
        function dismiss() { dismissals++ }
    }
    Component { id: broom; Tidy { width: 500; focus: true } }
    QtObject {
        id: attic
        property var calls: []
        property bool busy: false
        property var state: ({ trouble: "", copies: { old: 3 } })
        function browse() { calls = calls.concat(["browse"]) }
        function clear() { calls = calls.concat(["clear"]) }
        function discard(id, seal) { calls = calls.concat(["discard " + id + " " + seal]) }
    }
    TestCase {
        name: "Tidy"
        when: windowShown
        function test_nothingGoesWithoutTwoClicks() {
            attic.calls = []
            const page = createTemporaryObject(broom, root, { jobs: attic })
            const part = name => findChild(page, name)
            compare(attic.calls, ["browse"])
            verify(!part("clear").visible)
            attic.state = { trouble: "", copies: { old: 3, looked: true, safe: 2, freed: 5e6, total: 6e6, asks: [{ id: "job-4", title: "Skip", about: "Not in your project: a.md.", bytes: 1e6, folder: "/x", stuck: false, seal: "s4" }, { id: "job-5", title: "Odd", about: "Moved.", bytes: 0, folder: "/y", stuck: true, seal: "s5" }] } }
            compare(part("clear").text, "Remove 2 copies")
            verify(part("summary").text.includes("6 MB"))
            tryVerify(() => part("removejob-4")?.visible)
            tryVerify(() => part("removejob-5") !== null)
            verify(!part("removejob-5").visible)
            part("removejob-4").clicked()
            compare(attic.calls, ["browse"])
            verify(part("surejob-4").visible)
            part("keepjob-4").clicked()
            verify(!part("surejob-4").visible)
            part("removejob-4").clicked()
            part("surejob-4").clicked()
            compare(attic.calls, ["browse", "discard job-4 s4"])
            part("clear").clicked()
            compare(attic.calls[2], "clear")
            attic.state = { trouble: "", copies: { old: 0, looked: true, safe: 0, freed: 0, total: 0, asks: [] } }
            verify(part("summary").text.startsWith("All tidy"))
            compare([999, 45000, 3.2e6, 2.45e9].map(page.size), ["less than 1 KB", "45 KB", "3 MB", "2.5 GB"])
        }
    }
    TestCase {
        name: "Choices"
        when: windowShown
        function test_chiefsQuestionsDontStopYou() {
            const before = chief.state
            const page = createTemporaryObject(planner, root, { jobs: chief })
            const part = name => findChild(page, name)
            tryVerify(() => part("approve") !== null)
            verify(!part("query").visible && !part("recast").visible)
            const asks = [{ ask: "Which clock?", options: ["24 hours", "AM and PM"], took: "24 hours" }]
            chief.state = Object.assign({}, before, { plan: Object.assign({}, before.plan, { asks: asks }) })
            tryVerify(() => part("option1") !== null)
            verify(part("approve").visible && part("approve").enabled)
            waitForRendering(page)
            const card = part("query"), start = part("approve")
            verify(card.mapToItem(page, 0, 0).y >= 0 && part("drafts").mapToItem(page, 0, part("drafts").height).y <= start.mapToItem(page, 0, 0).y)
            part("option1").clicked()
            compare(chief.answers, ["Which clock? AM and PM"])
            chief.state = Object.assign({}, before, { plan: Object.assign({}, before.plan, { asks: [], changed: true }) })
            verify(!part("approve").visible && !part("later").visible && part("recast").visible)
            part("recast").clicked()
            compare(chief.answers.length, 2)
            chief.answers = []
            chief.state = before
        }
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
            compare(chief.approved[0].maker, "codex")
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
        function test_sayingWhatYouMeant() {
            const page = createTemporaryObject(planner, root, { jobs: chief })
            const part = name => findChild(page, name)
            const before = chief.state
            tryVerify(() => part("wrong")?.visible)
            part("wrong").clicked()
            verify(part("meant").visible && part("meant").activeFocus)
            verify(!part("replan").enabled)
            part("meant").text = "Only the sign in page"
            part("replan").clicked()
            compare(chief.meant, "Only the sign in page")
            chief.state = Object.assign({}, before, { plan: Object.assign({}, before.plan, { thinking: true }) })
            verify(!part("approve").enabled && !part("drafts").enabled && !part("over").visible)
            compare(part("leave").text, "Stop")
            part("leave").clicked()
            compare(chief.dismissals, 1)
            chief.state = Object.assign({}, before, { plan: Object.assign({}, before.plan, { slip: "Codex is out." }) })
            verify(part("approve").enabled)
            verify(part("slip").visible && part("slip").text.includes("hasn't changed"))
            compare(part("meant").text, "Only the sign in page")
            chief.state = Object.assign({}, before, { plan: Object.assign({}, before.plan, { number: 2 }) })
            verify(!part("meant").visible)
            chief.state = before
        }
        function test_modelsAreGroupedByProvider() {
            const old = chief.state
            const levels = ["low", "medium"]
            chief.state = Object.assign({}, old, { makers: old.makers.concat([{ id: "claude", name: "Claude Code", company: "Anthropic", allowed: true, fit: "ready", about: "" }]), models: [{ id: "sol", name: "Sol", about: "", efforts: ["low", "medium", "xhigh"], maker: "codex" }, { id: "opus", name: "Opus", about: "", efforts: levels, maker: "claude" }, { id: "haiku", name: "Haiku", about: "", efforts: levels, maker: "claude" }] })
            const page = createTemporaryObject(planner, root, { jobs: chief })
            const part = name => findChild(page, name)
            tryVerify(() => part("engine") !== null)
            compare(part("engine").text, "Sol from Codex")
            part("tune").clicked()
            verify(part("modelsol") !== null && part("modelopus") === null)
            part("handclaude").clicked()
            tryVerify(() => part("modelopus") !== null)
            verify(part("modelopus").checked)
            part("modelhaiku").clicked()
            page.save()
            compare(chief.amended[0].model, "haiku")
            compare(chief.amended[0].maker, "claude")
            compare(chief.amended[0].effort, "medium")
            chief.state = old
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
            compare(findChild(page, "note").text, "The builder: Tests need packages.")
            verify(findChild(page, "reason").text.includes("have it checked"))
            verify(findChild(page, "trust").visible && findChild(page, "retry").visible)
            findChild(page, "trust").clicked()
            findChild(page, "retry").clicked()
            compare(office.calls, ["check 7", "redo 7"])
            office.calls = []
            verify(!findChild(page, "plea").visible)
            findChild(page, "reword").clicked()
            verify(findChild(page, "plea").visible && !findChild(page, "trust").visible)
            verify(!findChild(page, "sendWish").enabled)
            findChild(page, "neverMind").clicked()
            verify(findChild(page, "trust").visible)
            findChild(page, "reword").clicked()
            findChild(page, "plea").text = "Make it blue"
            findChild(page, "sendWish").clicked()
            compare(office.calls, ["redo 7 Make it blue"])
            verify(!findChild(page, "plea").visible)
            compare(page.told({ who: "You", event: "wants: Make it blue" }), "You asked: Make it blue")
            office.calls = []
            office.state = old
        }
        function test_correctionsAreRemembered() {
            const old = office.state
            office.calls = []
            const page = createTemporaryObject(screen, root, { jobs: office })
            const from = [{ id: 1, words: "Show euros", job: "One" }, { id: 2, words: "Put euros on it", job: "Two" }]
            const lesson = (id, stage, caught) => ({ id: id, title: "Prices show euros", stage: stage, work: 7, caught: caught, from: from })
            const learnt = findChild(page, "learnt")
            verify(!learnt.visible)
            office.state = Object.assign({}, old, { lessons: { provable: true, once: [{ id: 5, words: "Shorter titles", job: "Three" }], all: [lesson(1, "told", ""), lesson(2, "making", ""), lesson(3, "checked", "2026-12-30")] } })
            verify(learnt.visible)
            learnt.clicked()
            const part = name => findChild(findChild(page, "past"), name)
            tryVerify(() => part("lesson1") !== null)
            compare(part("standing1").text, "Every bot is reminded of this.")
            compare(part("standing2").text, "A bot is writing a check for it.")
            compare(part("standing3").text, "Checked on every job. Last caught 30 December.")
            verify(part("train1").visible && part("unlearn1").visible && !part("visit1").visible)
            verify(!part("train2").visible && !part("unlearn2").visible && part("visit2").visible)
            verify(!part("train3").visible && !part("visit3").visible)
            part("train1").clicked()
            part("unlearn1").clicked()
            part("split2").clicked()
            part("mind5").clicked()
            compare(office.calls, ["train 1", "unlearn 1", "split 2", "mind 5"])
            office.calls = []
            verify(!part("name1").visible && !part("rename3").visible)
            part("rename1").clicked()
            verify(part("name1").visible && part("name1").activeFocus && !part("lesson1").visible)
            compare(part("name1").text, "Prices show euros")
            keyClick(Qt.Key_Escape)
            verify(!part("name1").visible && findChild(page, "past").visible)
            part("rename1").clicked()
            part("name1").text = "Prices are in euros"
            keyClick(Qt.Key_Return)
            compare(office.calls, ["rename 1 Prices are in euros"])
            verify(!part("name1").visible)
            office.state = Object.assign({}, old, { lessons: { provable: true, once: [], all: [Object.assign(lesson(1, "told", ""), { faded: true })] } })
            verify(part("standing1").text.startsWith("The files this was about are gone"))
            verify(part("unlearn1").primary && !part("train1").primary)
            office.state = Object.assign({}, old, { lessons: { provable: false, once: [], all: [lesson(1, "told", "")] } })
            verify(!part("train1").visible && part("unlearn1").visible)
            verify(part("about").text.startsWith("This project has no tests"))
            part("done").clicked()
            verify(!findChild(page, "past").visible)
            office.calls = []
            office.state = old
        }
        function test_decisionsCanBeChanged() {
            const old = office.state
            office.calls = []
            const page = createTemporaryObject(screen, root, { jobs: office })
            office.state = Object.assign({}, old, { decisions: [{ id: 3, ask: "Which clock?", answer: "24 hours" }, { id: 4, ask: "First day?", answer: "Monday" }] })
            verify(findChild(page, "learnt").visible)
            findChild(page, "learnt").clicked()
            const part = name => findChild(findChild(page, "past"), name)
            tryVerify(() => part("decision3") !== null)
            compare(part("decision3").text, "Which clock? 24 hours")
            part("redecide3").clicked()
            verify(part("answer3").activeFocus)
            keyClick(Qt.Key_Escape)
            verify(!part("answer3").visible && findChild(page, "past").visible)
            part("redecide3").clicked()
            part("answer3").text = "AM and PM"
            keyClick(Qt.Key_Return)
            part("undecide4").clicked()
            compare(office.calls, ["redecide 3 AM and PM", "redecide 4 "])
            part("done").clicked()
            office.calls = []
            office.state = old
        }
        function test_endToEnd() {
            const old = office.state
            const job = { id: 7, title: "Sign in", goal: "", owner: "Ada", project: "Shop", phase: 0, ending: 0, standing: "waiting", ready: false, link: "", maker: "Codex", model: "", effort: "", paths: [], strays: [], proof: [], log: [], contributors: [], expects: [], steps: [], story: [] }
            const shop = Object.assign({}, old.project, { maker: "Codex" })
            const show = (github, more) => office.state = Object.assign({}, old, { waiting: 0, project: shop, jobs: [job], github: Object.assign({ repo: "me/shop", ahead: 0, files: [], links: [] }, github) }, more)
            office.calls = []
            show({}, { waiting: 1, project: Object.assign({}, shop, { picked: false, reach: 0 }), makers: [Object.assign({}, old.makers[0], { allowed: true })] })
            const page = createTemporaryObject(screen, root, { jobs: office })
            const part = name => findChild(page, name)
            compare(part("reach").text, "Choose a mode")
            part("begin").clicked()
            verify(page.reaching)
            compare(office.calls, [])
            verify(part("reach2").checked)
            compare(part("reached").text, "Use Hands-off")
            keyClick(Qt.Key_Up)
            verify(part("reach1").checked)
            part("reach2").clicked()
            part("reached").clicked()
            compare(office.calls, ["extend 2", "start"])
            verify(!page.reaching && page.wanted === "")
            show({ chosen: true, deliver: true }, { waiting: 1, project: Object.assign({}, shop, { picked: true, reach: 2 }) })
            compare(part("reach").text, "Hands-off")
            part("reach").clicked()
            compare(part("reached").text, "Keep Hands-off")
            part("unreached").clicked()
            part("begin").clicked()
            compare(office.calls, ["extend 2", "start", "start"])
            const merged = { space: "together-1", check: 0, jobs: [7], files: ["a.md", "b.md"], base: "1234" }
            show({ chosen: true, deliver: true, sending: true }, { merged, jobs: [Object.assign({}, job, { phase: 3, ending: 1, standing: "done" })] })
            verify(part("news").text.includes("Opening a pull request"))
            verify(!part("accept").visible)
            show({ chosen: true, deliver: true, links: ["https://one", "https://two"], advice: { "https://two": "Safe to merge." } }, { jobs: [Object.assign({}, job, { phase: 3, ending: 7, standing: "reviewing", link: "https://two" })] })
            verify(part("news").text.includes("2 pull requests are waiting"))
            verify(part("advice").visible)
            compare(part("advice").text, "Safe to merge.")
            verify(part("visit").visible && part("visit").primary && !part("drop").visible)
            compare(page.link, "https://two")
            verify(!part("merge").visible)
            const waiting = [Object.assign({}, job, { phase: 3, ending: 7, standing: "reviewing", link: "https://two" })]
            show({ chosen: true, deliver: true, links: ["https://one", "https://two"], safe: ["https://two"], advice: { "https://two": "Safe to merge." } }, { jobs: waiting })
            verify(part("merge").visible && part("merge").primary && part("visit").visible && !part("visit").primary)
            office.calls = []
            part("merge").clicked()
            compare(office.calls, ["merge https://two"])
            show({ chosen: true, deliver: true, merging: true, links: ["https://two"], safe: ["https://two"], advice: { "https://two": "Safe to merge." } }, { jobs: waiting })
            compare(part("news").text, "Merging it.")
            show({ chosen: true, deliver: true, links: ["https://two"], stale: ["https://two"], advice: { "https://two": "Your main branch changed after this was tested." } }, { jobs: waiting })
            verify(part("renew").visible && part("renew").primary && !part("visit").primary && !part("merge").visible)
            office.calls = []
            part("renew").clicked()
            compare(office.calls, ["renew https://two"])
            const landed = [Object.assign({}, job, { phase: 3, ending: 5, standing: "done" })]
            show({ chosen: true, deliver: true }, { jobs: landed })
            verify(!part("undo").visible)
            show({ chosen: true, deliver: true, undo: [{ job: 7, note: "Undoing this also undoes \"B\"." }] }, { jobs: landed })
            verify(part("undo").visible)
            office.calls = []
            part("undo").clicked()
            compare(office.calls, ["undo 7"])
            verify(page.explain(landed[0]).includes("also undoes"))
            const undone = Object.assign({}, landed[0], { story: [{ who: "You", event: "undid it" }] })
            show({ chosen: true, deliver: true }, { jobs: [undone] })
            verify(page.explain(undone).includes("taken out again"))
            verify(!part("earned").visible && !part("halt").visible)
            show({ chosen: true, deliver: true, alone: "The app merged \"A\" and \"B\"." }, { jobs: landed })
            verify(part("alone").visible && part("greet").visible && part("greet").parent.visible)
            office.calls = []
            part("greet").clicked()
            compare(office.calls, ["greet"])
            show({ chosen: true, deliver: true }, { jobs: landed })
            verify(!part("alone").visible && !part("greet").visible)
            show({ chosen: true, deliver: true, earned: true }, { jobs: landed })
            verify(part("earned").visible)
            part("earned").clicked()
            verify(page.trusting)
            tryVerify(() => part("trusted") !== null)
            office.calls = []
            part("trusted").clicked()
            compare(office.calls, ["trust true"])
            verify(!page.trusting)
            show({ chosen: true, deliver: true, trusted: true }, { jobs: landed })
            verify(part("halt").visible && !part("earned").visible)
            compare(part("halt").text, "Stop merging")
            part("halt").clicked()
            show({ chosen: true, deliver: true, trusted: true, held: true }, { jobs: landed })
            compare(part("halt").text, "Allow merging")
            part("halt").clicked()
            compare(office.calls, ["trust true", "hold true", "hold false"])
            show({ chosen: true, deliver: true, merging: true, links: ["https://two"], safe: ["https://two"], advice: { "https://two": "Safe to merge." } }, { jobs: waiting })
            verify(!part("merge").visible && !part("advice").visible)
            office.calls = []
            show({ chosen: true, deliver: false }, { merged, jobs: [Object.assign({}, job, { phase: 3, ending: 1, standing: "done" })] })
            part("accept").clicked()
            verify(page.sending)
            part("wait").clicked()
            compare(office.calls, [])
            part("accept").clicked()
            part("keep").clicked()
            part("accept").clicked()
            part("carry").clicked()
            compare(office.calls, ["accept", "offer"])
            const clash = Object.assign({}, merged, { proven: false, tried: { result: 1, mixed: true, note: "Finish a book: The count is wrong." } })
            show({ chosen: true, deliver: false }, { merged: clash, jobs: [Object.assign({}, job, { phase: 3, ending: 1, standing: "done" })] })
            verify(part("news").text.includes("Finish a book: The count is wrong. Send a job back"))
            verify(part("overlook").visible && !part("accept").enabled)
            part("overlook").clicked()
            compare(office.calls.pop(), "excuse 0")
            show({ chosen: true, deliver: false }, { merged: Object.assign({}, clash, { waiting: true }) })
            verify(!part("overlook").visible)
            show({ chosen: true, ahead: 1 }, {})
            part("send").clicked()
            part("carry").clicked()
            compare(office.calls, ["accept", "offer", "send"])
            office.calls = []
            office.state = old
        }
        function test_planIsEasyToFind() {
            const old = office.state
            office.state = Object.assign({}, old, { waiting: 0, project: Object.assign({}, old.project, { maker: "Codex" }), jobs: [{ id: 1, title: "Old", owner: "Ada", phase: 3, ending: 5, paths: [], story: [], strays: [], proof: [], steps: [], contributors: [], expects: [] }], plan: { own: false, jobs: [{ title: "New" }] } })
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
        function test_theGuideIsOfferedOnce() {
            const old = office.state
            const job = paths => ({ id: 1, title: "Old", owner: "Ada", phase: 3, ending: 5, paths: paths, story: [], strays: [], proof: [], steps: [], contributors: [], expects: [] })
            const put = (guided, maker, jobs) => office.state = Object.assign({}, old, { waiting: 0, guided: guided, jobs: jobs, project: Object.assign({}, old.project, { maker: maker }) })
            const page = createTemporaryObject(screen, root, { jobs: office })
            const part = name => findChild(page, name)
            put(false, "", [])
            verify(!part("guideFirst").visible)
            put(true, "Helper", [])
            verify(!part("guideFirst").visible)
            put(false, "Helper", [])
            verify(part("guideFirst").visible && !part("guide")?.visible)
            office.calls = []
            part("guideFirst").clicked()
            compare(office.calls, ["introduce"])
            put(false, "Helper", [job(["hours.md"])])
            tryVerify(() => part("guide")?.visible)
            verify(!part("guideFirst").visible)
            put(false, "Helper", [Object.assign(job([".factory"]), { ending: 1, standing: "done" })])
            tryVerify(() => !part("guide")?.visible)
            office.calls = []
            office.state = old
        }
        function test_realWorkAsksFirst() {
            const page = createTemporaryObject(screen, root, { jobs: office })
            page.go("start")
            verify(page.hiring)
            compare(office.calls, [])
            findChild(page, "decline").clicked()
            verify(!page.hiring)
            compare(office.calls, [])
            page.go("start")
            const part = name => findChild(page, name)
            verify(!part("agree").enabled)
            verify(!part("sent").text.includes("OpenAI"))
            part("pickclaude").clicked()
            compare(part("agree").text, "Allow Claude Code")
            verify(part("sent").text.includes("sent to Anthropic and uses your Claude Code limits."))
            part("pickcodex").clicked()
            compare(part("agree").text, "Allow Codex and Claude Code")
            verify(part("sent").text.includes("OpenAI and Anthropic"))
            part("agree").clicked()
            compare(office.calls, ["hire claude+codex", "start"])
            verify(!page.hiring && page.wanted === "")
        }
        function test_permissionCanBeTakenBack() {
            const old = office.state
            office.calls = []
            office.state = Object.assign({}, old, { project: Object.assign({}, old.project, { maker: "Codex" }), makers: [Object.assign({}, old.makers[0], { allowed: true }), Object.assign({}, old.makers[1], { fit: "unsafe", about: "Bots won't use this version." })] })
            const page = createTemporaryObject(screen, root, { jobs: office })
            const part = name => findChild(page, name)
            part("hire").clicked()
            verify(part("pickcodex").checked && !part("agree").enabled)
            verify(!part("pickclaude").enabled)
            part("pickcodex").clicked()
            compare(part("agree").text, "Take back permission")
            part("agree").clicked()
            compare(office.calls, ["hire "])
            office.calls = []
            office.state = old
        }
        function test_usageIsPlain() {
            const page = createTemporaryObject(screen, root, { jobs: office })
            compare(page.bill([]), "")
            compare(page.bill([{ maker: "Codex", what: "work", seconds: 200, tokens: 12345, unsure: false }, { maker: "Claude Code", what: "check", seconds: 0, tokens: 0, unsure: true }]), "Codex worked for 3 min, 12,345 tokens\nClaude Code checked for 1 s, tokens unknown")
            verify(page.bill([{ maker: "Codex", what: "work", seconds: 3700, tokens: 50, unsure: true }]).includes("1 h 2 min, at least 50 tokens"))
        }
        function test_anotherProviderCanTakeOver() {
            const old = office.state
            const job = { id: 7, title: "Sign in", goal: "", owner: "Ada", phase: 2, ending: 3, standing: "waiting", why: "Your Codex limit is used up for now.", ready: false, link: "", maker: "Codex", model: "", effort: "", paths: [], strays: [], proof: [], steps: [], contributors: [], expects: [], welcome: true, others: [{ id: "claude", name: "Claude Code" }], story: [{ who: "Ada", event: "worked with Codex" }, { who: "Bo", event: "checked with Claude Code" }, { who: "Ada", event: "moved to Claude Code" }] }
            office.calls = []
            office.state = Object.assign({}, old, { waiting: 0, project: Object.assign({}, old.project, { maker: "Codex and Claude Code" }), jobs: [job] })
            const page = createTemporaryObject(screen, root, { jobs: office })
            tryVerify(() => findChild(page, "shiftclaude") !== null)
            compare(findChild(page, "shiftclaude").text, "Continue with Claude Code")
            compare(findChild(page, "resume").text, "Try Codex again")
            verify(findChild(page, "shiftclaude").primary && !findChild(page, "resume").primary)
            verify(findChild(page, "reason").text.includes("Claude Code can carry on"))
            findChild(page, "shiftclaude").clicked()
            compare(office.calls, ["shift 7 claude"])
            compare(job.story.map(entry => page.told(entry)), ["The builder started working with Codex", "A reviewer checked it with Claude Code", "This job moved to Claude Code"])
            office.state = Object.assign({}, office.state, { jobs: [Object.assign({}, job, { welcome: false })] })
            verify(!findChild(page, "resume").visible)
            office.calls = []
            office.state = old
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
            tryVerify(() => page.state.people !== undefined, 60000)
            jobs.choose("shop")
            tryVerify(() => page.project.name === "Shop", 60000)
            verify(!page.project.ruled)
            page.rulesWanted("shop")
            compare(window.view, "rules")
            const rules = window.rules
            compare(rules.state.project, "shop")
            rules.set(2, 1)
            rules.save("Start")
            compare(window.view, "jobs")
            tryVerify(() => page.project.ruled, 60000)
            compare(page.project.name, "Shop")
            window.view = "rules"
            rules.set(4, 1)
            rules.save("Again")
            compare(window.view, "rules")
        }
    }
}
