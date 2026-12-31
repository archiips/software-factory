import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: host
    width: 1280
    height: 820
    Component {
        id: maker
        Policies { anchors.fill: parent; focus: true; running: ({"Storefront": 2}) }
    }
    TestCase {
        name: "Policies"
        when: windowShown
        property var rules
        property var page
        function init() {
            host.width = 1280
            host.height = 820
            rules = workshop.freshRules()
            page = createTemporaryObject(maker, host, {rules})
            part("rules").forceActiveFocus()
            waitForRendering(page)
        }
        function part(name) { return findChild(page, name) }
        function type(text) { for (const letter of text) keyClick(letter) }
        function press(name) {
            tryVerify(() => part(name)?.visible, 2000, name + " never appeared")
            const item = part(name)
            if (isPolishScheduled(item.parent))
                waitForItemPolished(item.parent)
            mouseClick(item)
        }
        function version() { return rules.state.revision }
        function test_removingAsksFirst() {
            verify(!part("leave").visible)
            const real = { projects: [{ id: "shop", name: "Shop", folder: "/work/shop", dirty: false }], project: "shop", revision: 1, rules: [] }
            const book = createTemporaryQmlObject("import QtQuick; QtObject { property var state; signal changed; function select(id) {} }", host)
            book.state = real
            const staff = createTemporaryQmlObject("import QtQuick; QtObject { property var state: ({ copied: true, trouble: '' }); property bool busy: false; property string gone: ''; function leave(id) { gone = id } }", host)
            page.visible = false
            page = createTemporaryObject(maker, host, { rules: book, jobs: staff })
            waitForRendering(page)
            press("leave")
            tryVerify(() => part("stay")?.visible)
            verify(part("copies").visible)
            press("stay")
            compare(page.sheet, "")
            compare(staff.gone, "")
            press("leave")
            press("sure")
            compare(staff.gone, "shop")
            staff.state = { copied: false, trouble: "One job isn't finished." }
            tryCompare(part("refused"), "text", "One job isn't finished.")
            verify(!part("copies").visible)
            compare(page.sheet, "leave")
            book.state = { projects: [{ id: "sample", name: "Sample", folder: "", dirty: false }], project: "sample", revision: 1, rules: [] }
            book.changed()
            compare(page.sheet, "")
            verify(!part("leave").visible)
        }
        function test_aReportSaysWhereItWent() {
            verify(!part("tell").visible)
            const book = createTemporaryQmlObject("import QtQuick; QtObject { property var state; signal changed }", host)
            book.state = { projects: [{ id: "shop", name: "Shop", folder: "/work/shop", dirty: false }], project: "shop", revision: 1, rules: [] }
            const staff = createTemporaryQmlObject("import QtQuick; QtObject { signal told(url file); property var state: ({}); property bool busy: false; property string asked: ''; function tell(id) { asked = id } }", host)
            page.visible = false
            page = createTemporaryObject(maker, host, { rules: book, jobs: staff })
            waitForRendering(page)
            press("tell")
            compare(staff.asked, "shop")
            staff.told("")
            verify(part("summary").text.includes("couldn't be saved"))
            book.state = { projects: [{ id: "other", name: "Other", folder: "/work/other", dirty: false }], project: "other", revision: 1, rules: [] }
            verify(!part("summary").text.includes("couldn't be saved"))
        }
        function test_keyboardEditAndSave() {
            compare(page.current, 2)
            for (let i = 0; i < 5; ++i)
                keyClick(Qt.Key_Down)
            compare(page.current, 7)
            keyClick(Qt.Key_Left)
            compare(page.entry.mode, 2)
            verify(page.entry.weaker)
            compare(version(), 2)
            keySequence(StandardKey.Save)
            tryVerify(() => part("reason")?.activeFocus)
            verify(!part("save").enabled)
            keyClick(Qt.Key_Return)
            compare(version(), 2)
            type("too slow")
            verify(part("save").enabled)
            keyClick(Qt.Key_Return)
            compare(version(), 3)
            compare(page.sheet, "")
            verify(part("rules").activeFocus)
            compare(rules.state.history[0].reason, "too slow")
        }
        function test_cancelChangesNothing() {
            page.current = 7
            press("mode0")
            verify(rules.state.dirty)
            press("review")
            tryVerify(() => part("reason")?.activeFocus)
            compare(part("affects").text, "Applies to new tasks in Storefront only. 2 running tasks keep the rules they started with.")
            keyClick(Qt.Key_Escape)
            compare(page.sheet, "")
            compare(version(), 2)
            press("discard")
            verify(!rules.state.dirty)
            compare(page.entry.mode, 3)
        }
        function test_defaultByKeyboard() {
            page.current = 7
            verify(!page.entry.inherited)
            keyClick(Qt.Key_Backspace)
            verify(page.entry.inherited)
            compare(page.entry.mode, 0)
        }
        function test_draftDoesNotFollowToAnotherProject() {
            page.current = 5
            keyClick(Qt.Key_Right)
            compare(page.entry.mode, 1)
            press("project Design system")
            compare(page.entry.mode, 0)
            verify(!rules.state.dirty)
            verify(part("project Storefront").marked)
            press("project Storefront")
            compare(page.entry.mode, 1)
        }
        function test_firstSetupWithChecklist() {
            press("project Help center")
            verify(!part("review").enabled)
            verify(part("summary").text.startsWith("\"Tests pass\" needs a check"))
            keySequence(StandardKey.Save)
            compare(page.sheet, "")
            press("check1")
            tryVerify(() => part("action0") !== null)
            part("action0").forceActiveFocus()
            type("search")
            keyClick(Qt.Key_Tab)
            verify(part("expected0").activeFocus, "focus was lost after saving the first field")
            verify(!part("review").enabled)
            type("results")
            keyClick(Qt.Key_Return)
            verify(part("review").enabled)
            compare(rules.state.steps[0].action, "search")
            press("review")
            tryVerify(() => part("reason")?.activeFocus)
            type("no tests")
            keyClick(Qt.Key_Return)
            compare(version(), 1)
            compare(part("history").visible, true)
        }
        function test_readOnlyIsAChoice() {
            press("project Help center")
            press("readonly")
            compare(part("readonly").text, "Read-only")
            compare(version(), 0)
        }
        function test_conflictIsExplained() {
            const other = workshop.sameRules()
            other.set(5, 1)
            other.save("")
            page.current = 0
            keyClick(Qt.Key_Left)
            page.open("review")
            tryVerify(() => part("reason")?.activeFocus)
            type("noise")
            keyClick(Qt.Key_Return)
            verify(rules.state.conflict)
            compare(page.sheet, "review")
            verify(!part("save").visible)
            press("catchup")
            verify(!rules.state.conflict)
            compare(version(), 3)
            verify(rules.state.rules[5].weaker)
        }
        function test_restoreMakesNewVersion() {
            press("history")
            tryVerify(() => part("restore1") !== null)
            press("restore1")
            tryCompare(page, "sheet", "review")
            tryVerify(() => part("reason")?.activeFocus)
            type("simpler")
            keyClick(Qt.Key_Return)
            compare(version(), 3)
            compare(rules.state.history.length, 3)
        }
        function test_editingKeepsYourPlace() {
            host.width = 920
            host.height = 600
            waitForRendering(page)
            for (let i = 0; i < 5; ++i)
                keyClick(Qt.Key_Down)
            const list = part("rules")
            const row = part("rule7")
            tryCompare(list, "contentY", list.contentHeight - list.height)
            const at = list.contentY
            verify(at > 0)
            keyClick(Qt.Key_Left)
            compare(page.entry.mode, 2)
            compare(list.contentY, at)
            compare(list.currentIndex, 7)
            compare(part("rule7"), row)
            page.current = 2
            const option = part("check1")
            option.forceActiveFocus()
            keyClick(Qt.Key_Space)
            compare(page.entry.check, 1)
            verify(option.activeFocus, "focus was lost after choosing a check")
        }
        function told() { return page.outcomes.map(line => line[1] + ": " + line[2]) }
        function test_outcomesMatchTheChosenRule() {
            compare(told(), ["The tests pass: This rule is met", "A test fails: Work stops until it's fixed", "The tests haven't run yet: Work waits"])
            press("mode2")
            compare(told()[1], "A test fails: You see a warning, work carries on")
            press("mode1")
            compare(told(), [])
            page.current = 3
            compare(told(), ["Nothing can check this yet: You see a warning every time"])
            page.current = 6
            press("mode3")
            compare(told(), ["It isn't set up yet: Choose or set up a check below before you save"])
        }
        function test_reviewShowsOnlyWhatChanges() {
            page.current = 7
            press("mode0")
            compare(page.shifts.map(shift => shift.title + ": " + shift.before + " → " + shift.after), ["Nobody else reviewed it: Waiting for proof → Verified"])
        }
        function test_missingToolCannotBeRequired() {
            page.current = 6
            press("mode3")
            verify(page.entry.blocked)
            verify(!part("review").enabled)
        }
        function test_smallWindowKeepsSaveVisible() {
            host.width = 920
            host.height = 600
            page.current = 7
            keyClick(Qt.Key_Left)
            page.open("review")
            tryVerify(() => part("save") !== null)
            waitForRendering(page)
            const at = part("save").mapToItem(page, 0, 0)
            verify(at.y > 0 && at.y + part("save").height < 600, "save is at " + at.y)
        }
    }
}
