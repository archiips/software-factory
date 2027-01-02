import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: root
    width: 1280
    height: 820
    QtObject {
        id: crew
        property bool busy: false
        property var state: ({})
        property var calls: []
        function look() {}
        function choose(project) { calls.push("choose " + project) }
        function merge(link) { calls.push("merge " + link) }
    }
    Needs { id: page; x: 228; width: 1052; height: 820; jobs: crew }
    Side { id: side; height: 820; jobs: crew; view: "needs" }
    SignalSpy { id: looked; target: page; signalName: "looked" }
    SignalSpy { id: weighed; target: page; signalName: "weighed" }
    SignalSpy { id: planned; target: page; signalName: "planned" }
    SignalSpy { id: opened; target: side; signalName: "opened" }
    TestCase {
        name: "Needs"
        when: windowShown
        readonly property var sites: [{ id: "shop", name: "Shop", real: true }, { id: "cafe", name: "Cafe", real: true }]
        readonly property var safe: ({ kind: "pull", title: "Show prices", project: "cafe", place: "Cafe", owner: "Ada", job: 4, link: "x/4", advice: "Safe to merge. Everything was tried.", safe: true, stage: 3 })
        readonly property var risky: ({ kind: "pull", title: "Sign in", project: "shop", place: "Shop", owner: "Bo", job: 5, link: "x/5", advice: "Look closely. This changes sign-in.", safe: false, stage: 3 })
        function show(inbox, places = sites) {
            crew.state = { project: { id: "shop" }, projects: places, inbox: Object.assign({ needs: [], moving: [], landed: [], free: true }, inbox) }
        }
        function part(name) { return findChild(page, name) }
        function init() { crew.calls = []; side.folded = false; side.every = false; looked.clear(); weighed.clear(); planned.clear(); opened.clear() }
        function test_onlySafeWorkCanBeMergedHere() {
            show({ needs: [safe, risky] })
            compare(part("headline").text, "2 things need you.")
            verify(part("merge0").visible)
            verify(!part("merge1").visible)
            compare(part("why1").text, risky.advice)
            part("merge0").clicked()
            compare(crew.calls, ["choose cafe", "merge x/4"])
            part("look1").clicked()
            compare(weighed.signalArguments[0][0], "shop")
            compare(weighed.signalArguments[0][1], 5)
            compare(looked.count, 0)
            show({ needs: [{ kind: "job", standing: "held", title: "Hours", project: "shop", place: "Shop", job: 9, stage: 0 }] })
            part("look0").clicked()
            compare(looked.signalArguments[0][1], 9)
        }
        function test_mergingWaitsForChief() {
            show({ needs: [safe], free: false })
            verify(!part("merge0").enabled)
            show({ needs: [Object.assign({}, safe, { project: "shop" })], free: false })
            verify(part("merge0").enabled)
        }
        function test_plansOpenThePlan() {
            show({ needs: [{ kind: "plan", title: "A menu", project: "cafe", place: "Cafe", owner: "Chief", count: 1 }] })
            compare(part("headline").text, "1 thing needs you.")
            compare(part("why0").text, "Chief planned 1 job.")
            part("look0").clicked()
            compare(planned.count, 1)
            compare(looked.count, 0)
        }
        function test_quietAndFirstDays() {
            show({})
            compare(part("headline").text, "Nothing needs you.")
            verify(!part("fresh").visible)
            show({ landed: [{ title: "Hours", project: "cafe", place: "Cafe", job: 2, when: Date.now() - 7200000, alone: true }] })
            part("view0").clicked()
            compare(weighed.signalArguments[0][1], 2)
            show({}, [{ id: "sample-practice", name: "Practice", real: false }])
            verify(part("fresh").visible)
        }
        function test_textNeverTouches_data() { return [620, 856, 1052, 1300].map(w => ({ tag: w, w })) }
        function test_textNeverTouches(row) {
            page.width = row.w
            show({ needs: [Object.assign({}, risky, { title: "A very long title ".repeat(12), advice: "A very long reason ".repeat(30) })], moving: [Object.assign({ standing: "working" }, risky, { title: "Long ".repeat(80) })] })
            waitForRendering(page)
            const card = part("need0"), look = part("look0"), why = part("why0")
            const ends = why.mapToItem(card, why.width, why.height)
            verify(why.width > 150)
            verify(ends.x < look.mapToItem(card, 0, 0).x && ends.y <= card.height)
            page.width = 1052
        }
        function test_sidebarCountsAndNames() {
            show({ needs: [safe, risky], moving: [{ title: "Search", project: "shop", place: "Shop", owner: "Cy", job: 6, standing: "checking", stage: 1 }] })
            compare(side.bots.map(bot => bot.title + ", " + bot.role), ["Show prices, Builder", "Sign in, Builder", "Search, Tester"])
            compare(side.working.map(bot => bot.title), ["Search"])
            compare(findChild(side, "bot0").Accessible.name, "Search, Tester, working")
            verify(!findChild(side, "bot1"))
            compare(findChild(side, "site-shop").aside, "2 jobs")
            compare(findChild(side, "site-cafe").aside, "1 job")
            verify(findChild(side, "goNeeds").loud)
            findChild(side, "bot0").clicked()
            compare(opened.signalArguments[0][1], 6)
            show({})
            verify(!findChild(side, "goNeeds").loud)
            compare(side.bots.length, 0)
        }
        function test_longListsAreShortened() {
            show({}, Array.from({ length: 9 }, (_, i) => ({ id: "p" + i, name: "Place " + i, real: true })))
            compare(side.shown.length, 5)
            compare(findChild(side, "every").text, "Show 4 more")
            findChild(side, "every").clicked()
            compare(side.shown.length, 9)
        }
        function test_foldedKeepsItsNames() {
            show({ needs: [risky] })
            side.folded = true
            compare(side.width, 64)
            compare(findChild(side, "site-shop").Accessible.name, "Shop, 1 job")
        }
    }
}
