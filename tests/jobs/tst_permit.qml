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
        name: "Permit"
        when: windowShown
        property var page: null
        function open(tests) {
            page = createTemporaryObject(screen, root, { jobs: workshop.projectJobs(true, tests) })
            tryVerify(() => page.state.people !== undefined, 60000)
            page.jobs.choose("shop")
            tryVerify(() => page.project.real, 60000)
            page.jobs.add({ title: "Prices", owner: "Ada", paths: ["prices.md"] })
            tryCompare(part("jobs"), "count", 1, 60000)
            press("begin")
            settle()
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
        function test_allowingRunsTheTests() {
            open("@echo Ran 3 tests in 0s")
            compare(part("status").text, "Waiting to run its tests")
            compare(part("permitTitle").text, "Let the app run this project's tests?")
            compare(part("permitText0").text, "test:\n\t@echo Ran 3 tests in 0s")
            compare(part("permitBefore0"), null)
            verify(!part("forbid").visible)
            part("checks").unfolded = true
            press("permit")
            tryVerify(() => part("said2.0")?.text === "3 tests passed.", 60000)
            verify(!part("permit").visible)
            verify(!part("output0").visible)
        }
        function test_everythingIsAskedAtOnce() {
            open("@echo Ran 3 tests in 0s")
            const card = part("permitCard")
            card.ask = { items: [{ label: "npm run test", text: "test: node", before: "test: old", use: "tests" }, { label: "npm ci", text: "npm ci\nlib 1.0", before: "", use: "packages" }], jobs: [1] }
            compare(part("permitBefore0").text, "test: old")
            compare(part("permitText1").text, "npm ci\nlib 1.0")
            verify(part("permitWhy").text.includes("Only installing packages uses the internet."))
            const spy = createTemporaryQmlObject("import QtTest; SignalSpy {}", root)
            spy.target = card
            spy.signalName = "allowed"
            press("permit")
            compare(Array.from(spy.signalArguments[0][0]), ["test: node", "npm ci\nlib 1.0"])
            card.ask = { items: [{ label: "npm ci", text: "npm ci\nlib 1.0", before: "", use: "packages" }], jobs: [1] }
            verify(part("notNow").visible)
            compare(part("permitTitle").text, "Let the app install this project's packages?")
        }
        function test_whatWasTriedIsShown() {
            open("@echo Ran 3 tests in 0s")
            const card = part("tried")
            verify(!card.visible)
            const item = (title, result, step, note) => ({ title: title, result: result, step: step, note: note, complaints: [], picture: "" })
            card.job = { phase: 3, ending: 1, standing: "broken", maker: "Helper", tried: { result: 1, note: "Something doesn't work the way the guide says.", items: [item("Order", 1, "click \"Buy\"", "It isn't on the page."), item("Prices", 0, "", "")] } }
            verify(card.visible)
            compare(part("triedResult0").text, "Doesn't work")
            compare(part("triedWhy0").text, "At this step: click \"Buy\". It isn't on the page.")
            compare(part("triedResult1").text, "Works")
            verify(!part("triedWhy1").visible)
            const spy = createTemporaryQmlObject("import QtTest; SignalSpy {}", root)
            spy.target = card
            spy.signalName = "excused"
            press("excuse")
            compare(spy.count, 1)
            card.job = { phase: 3, ending: 1, standing: "done", maker: "Helper", tried: { result: 8, note: "You said not now.", items: [] } }
            compare(part("triedNote").text, "You said not now.")
            verify(!part("excuse").visible && !part("tryAgain").visible)
            card.job = { phase: 3, ending: 1, standing: "done", maker: "Helper", tried: { result: 0, note: "", gap: "No bot finished testing this.", untested: ["Works offline."], items: [Object.assign(item("Prices", 9, "", "Hard to say."), { by: "Bo", change: "This job added this check." })] } }
            compare(part("triedGap").text, "No bot finished testing this.")
            compare(part("untested").text, "Not tried: Works offline.")
            compare(part("triedResult0").text, "Not sure")
            compare(part("triedChange0").text, "This job added this check.")
            verify(part("tryAgain").visible && !part("excuse").visible)
            card.job = { phase: 3, ending: 1, standing: "done", maker: "Helper", tried: {} }
            verify(!card.visible)
        }
        function test_projectsWithoutAGuideSaySo() {
            open("@echo Ran 3 tests in 0s")
            const card = part("tried")
            const job = (paths, more) => Object.assign({ phase: 3, ending: 1, standing: "done", maker: "Helper", paths: paths, tried: {} }, more)
            card.untaught = true
            card.job = job(["app.py"])
            verify(card.visible && part("unknown").visible)
            card.job = job(["README.md", "docs/a.md"])
            verify(!card.visible)
            card.job = job([".factory"])
            verify(!card.visible)
            card.job = job(["app.py"], { ending: 2 })
            verify(!card.visible)
            card.job = job(["app.py"], { maker: "" })
            verify(!card.visible)
            card.untaught = false
            card.job = job(["app.py"])
            verify(!card.visible)
        }
        function test_whatAToolPrintedIsShown() {
            open("@echo Ran 3 tests in 0s")
            const card = part("tried")
            const item = printed => ({ title: "List", result: 0, step: "", note: "", complaints: [], picture: "", printed: printed })
            card.job = { phase: 3, ending: 1, standing: "done", maker: "Helper", tried: { result: 0, note: "", items: [item("1. Buy milk\n2. Bread"), item("")] } }
            verify(part("printout0").visible && !part("printout1").visible)
            tryVerify(() => part("tried0").height > part("tried1").height + 30)
            verify(!part("shot0").visible)
        }
        function test_beforeAndAfterSitSideBySide() {
            open("@echo Ran 3 tests in 0s")
            const card = part("tried")
            const item = earlier => ({ title: "Prices", result: 0, step: "", note: "", complaints: [], picture: "/no/now.png", earlier: earlier })
            card.job = { phase: 3, ending: 1, standing: "done", maker: "Helper", tried: { result: 0, note: "", items: [item("/no/before.png"), item("")] } }
            compare(part("triedResult0").text, "Works, and looks different now")
            compare(part("triedResult1").text, "Works")
            verify(!part("past0").visible)
            part("shot0").forceActiveFocus()
            keyClick(Qt.Key_Return)
            part("shot1").forceActiveFocus()
            keyClick(Qt.Key_Return)
            tryVerify(() => part("past0").visible && part("shot0").width === part("past0").width)
            verify(part("past0").x + part("past0").width < part("shot0").x)
            compare(part("past0").y, part("shot0").y)
            verify(part("before0").y + part("before0").height <= part("past0").y)
            verify(part("shot0").y + part("shot0").height < part("tried0").height)
            verify(!part("past1").visible && part("shot1").width > part("shot0").width)
        }
        function test_failuresCanBeReadAndSentBack() {
            open("@test ! -e prices.md && echo Ran 1 test in 0s || { echo Prices are wrong; exit 1; }")
            press("permit")
            tryVerify(() => part("status").text === "Broke a rule", 60000)
            compare(part("said2.0").text, "The tests failed. They passed before this job.")
            verify(!part("printed0").visible)
            press("output0")
            verify(part("printed0").text.includes("Prices are wrong"))
            verify(part("printed0").visible)
            verify(part("redo").visible)
        }
        function test_missingTestsSayWhy() {
            open("@echo Ran 0 tests in 0s")
            press("permit")
            tryVerify(() => part("said2.0").text === "No tests were found.", 60000)
            compare(part("status").text, "Done, but not checked")
            verify(part("redo").visible && part("recheck").visible)
        }
    }
}
