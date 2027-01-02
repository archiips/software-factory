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
        name: "Jobs"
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
        function test_wholeStory() {
            open("0")
            verify(!part("add").visible)
            page.jobs.addPractice()
            tryCompare(part("jobs"), "count", 5, 60000)
            verify(!part("try").visible)
            compare(part("begin").text, "Start 5 jobs")
            compare(part("projectName").text, "Practice")
            compare(part("limit"), null)
            page.chosen = 3
            compare(part("status").text, "Waiting for \"Write the welcome note\"")
            press("begin")
            settle()
            verify(!part("begin").visible)
            compare(part("news").text, "3 jobs need you. 2 jobs ready to put together.")
            page.chosen = 1
            press("seek")
            compare(page.job.id, 2)
            press("seek")
            compare(page.job.id, 4)
            press("seek")
            compare(page.job.id, 5)
            press("seek")
            compare(page.job.id, 2)
            page.chosen = 2
            compare(part("status").text, "Changed files it wasn't given")
            verify(part("reason").text.includes("README.md"))
            press("combine")
            tryVerify(() => part("news").text.startsWith("Two jobs changed welcome.md"), 60000)
            page.chosen = 3
            press("drop")
            tryVerify(() => page.job.ending === 6, 60000)
            compare(page.rows[4].id, 3)
            page.chosen = 4
            compare(part("status").text, "Needs your answer")
            press("yes4.1")
            tryCompare(part("status"), "text", "Done and checked", 60000)
            page.chosen = 5
            compare(part("status").text, "Broke a rule")
            compare(part("result0").text, "Not met")
            verify(part("said0.0").text.includes("prices.py, line 1"))
            press("redo")
            settle()
            compare(part("status").text, "Done and checked")
            verify(!part("redo").visible)
            page.chosen = 2
            press("widen")
            tryVerify(() => page.job.ready, 60000)
            press("combine")
            tryVerify(() => part("news").text.startsWith("Put together and checked: README.md"), 60000)
            verify(part("news").text.includes("Based on commit " + page.merged.base + ". Your"))
            page.jobs.add({ title: "Later", owner: "Ada", paths: ["later.md"] })
            tryVerify(() => part("news").text.includes("1 job isn't included."), 60000)
            page.chosen = 6
            compare(part("status").text, "Ready to start")
            press("drop")
            tryVerify(() => page.outside === 0, 60000)
            page.chosen = 2
            verify(part("news").text.endsWith("Your project hasn't changed yet."))
            press("accept")
            tryCompare(part("status"), "text", "In the project", 60000)
            verify(part("practise").visible)
            verify(part("news").text.startsWith("All done."))
        }
        function test_oneButtonRunsEverything() {
            open("0")
            press("try")
            tryCompare(part("jobs"), "count", 5, 60000)
            settle()
            verify(page.rows.every(job => job.ending === 1))
        }
        function test_pauseAndHandOver() {
            open("700")
            page.jobs.add({ title: "One", owner: "Ada", paths: ["one.md"] })
            tryCompare(part("jobs"), "count", 1, 60000)
            press("begin")
            press("pause")
            tryCompare(part("status"), "text", "Paused", 60000)
            tryVerify(() => part("handOver").visible, 60000)
            press("handOver")
            tryVerify(() => page.job.owner === "Bo", 60000)
            press("resume")
            settle()
            compare(part("status").text, "Done and checked")
            compare(page.job.contributors.length, 2)
        }
        function test_continueAfterClosing() {
            workshop.cutShort()
            page = createTemporaryObject(screen, root, { jobs: workshop.sameJobs("0") })
            tryCompare(part("jobs"), "count", 1, 60000)
            compare(part("status").text, "Paused")
            verify(part("reason").text.startsWith("The app was closed. Its files are safe."), part("reason").text)
            compare(part("begin").text, "Continue 1 job")
            verify(!part("seek").visible)
            press("begin")
            settle()
            compare(part("status").text, "Done and checked")
        }
        function test_shortLists() {
            open("0")
            compare(page.few(["a", "b", "c", "d", "e", "f"]), "a, b, c, d and 2 more")
            compare(page.many(1, "bot"), "1 bot")
            compare(page.many(2, "bot"), "2 bots")
        }
        function test_keyboard() {
            open("0")
            page.jobs.addPractice()
            tryCompare(part("jobs"), "count", 5, 60000)
            part("jobs").forceActiveFocus()
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Down)
            compare(page.job.id, 3)
            compare(part("jobs").currentIndex, 2)
            keyClick(Qt.Key_Up)
            compare(page.job.id, 2)
            press("begin")
            settle()
            compare(page.job.id, 2)
            compare(part("jobs").currentIndex, 1)
            verify(part("jobs").activeFocus)
        }
        function test_nothingOverlaps() {
            open("0")
            page.jobs.addPractice()
            tryCompare(part("jobs"), "count", 5, 60000)
            press("begin")
            settle()
            press("combine")
            tryVerify(() => part("news").text.startsWith("Two jobs"), 60000)
            wait(50)
            const list = part("jobs"), box = part("together"), card = part("card")
            verify(list.height >= 62 * 2)
            verify(list.y + list.height <= box.y)
            verify(box.y + box.height <= 600 - 80)
            verify(card.y + card.height <= 600 - 80)
            verify(part("drop").mapToItem(card, 0, 0).y + 36 <= card.height)
        }
    }
}
