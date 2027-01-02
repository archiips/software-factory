import QtQuick
import QtTest
import "../../src/desktop"

Item {
    QtObject { id: agents; property var state: ({}); property var hands: ["Codex", "Claude Code"]; property bool busy: false }
    Component { id: shell; Main { panel: agents; view: "list" } }
    TestCase {
        id: suite
        name: "Reach"
        when: windowShown
        property var app: null
        function buttons(item, found) {
            for (const child of item.children) {
                if (!child.visible || !child.enabled || child.opacity === 0)
                    continue
                if (typeof child.clicked === "function" && child.down !== undefined && child.width > 0)
                    found.push(child)
                buttons(child, found)
            }
            return found
        }
        function label(item) { return item.Accessible.name || item.text || "" }
        function tour() {
            const seen = []
            for (let i = 0; i < 150; ++i) {
                keyClick(Qt.Key_Tab)
                const now = app.activeFocusItem
                if (now && seen.includes(now) && now === seen[0])
                    break
                if (now && !seen.includes(now))
                    seen.push(now)
            }
            return seen
        }
        function test_everyButtonHasANameAndATurn_data() {
            return ["needs", "office", "list", "timeline", "jobs", "rules", "live"].map(view => ({ tag: view, view }))
        }
        function begin(view) {
            app = createTemporaryObject(shell, suite, { controller: workshop.freshOffice(), jobs: workshop.freshJobs("0"), rules: workshop.freshRules() })
            verify(app)
            app.requestActivate()
            tryVerify(() => app.active)
            app.view = view
            app.jobs.look()
            tryVerify(() => !app.jobs.busy, 30000)
        }
        function allReached(least) {
            wait(300)
            const all = buttons(app.contentItem, [])
            verify(all.length >= least, all.length + " buttons")
            compare(all.filter(item => label(item) === "").map(item => item.toString() + " " + item.objectName), [])
            const seen = tour()
            compare(all.filter(item => !seen.includes(item)).map(label), [])
        }
        function test_everyButtonHasANameAndATurn(row) {
            begin(row.view)
            allReached(6)
        }
        function test_finishedWorkToo() {
            begin("jobs")
            app.jobs.addPractice()
            app.jobs.start()
            tryVerify(() => !app.jobs.busy && app.jobs.state.jobs?.length === 5 && app.jobs.state.jobs.every(job => job.phase === 3) && !app.jobs.state.checking, 60000)
            allReached(8)
        }
    }
}
