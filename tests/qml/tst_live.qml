import QtQuick
import QtTest
import "../../src/desktop"

Item {
    width: 920
    height: 600
    QtObject {
        id: fake
        property var state: ({})
        property var hands: ["Codex", "Claude Code"]
        property bool busy: false
        property int launched: -1
        property string decision: ""
        function start(mode) { launched = mode }
        function decide(key, grant) {
            decision = key + (grant ? ":yes" : ":no")
            state = {status: "Sending decision"}
        }
        function cancel() { busy = false }
        function acknowledge() { decision = "unguided"; state = {owner: "Codex", status: "Starting"} }
        function confirm(key) { decision = key }
    }
    Live { id: view; anchors.fill: parent; panel: fake }
    TestCase {
        name: "LiveActions"
        when: windowShown
        function button(item, label) {
            if (item.text === label && item.clicked !== undefined)
                return item
            for (let child of item.children) {
                let found = button(child, label)
                if (found)
                    return found
            }
            return null
        }
        function test_scopedActions() {
            compare(fake.launched, -1)
            mouseClick(button(view,"Run Claude Code"))
            compare(fake.launched, 1)
            fake.busy = true
            fake.state = {owner: "Codex", status: "Needs your decision", key: "a", action: "test", directory: "/tmp"}
            let command = findChild(view, "command")
            verify(command.visible)
            compare(command.text, "test\n/tmp")
            compare(command.font.family, "Menlo")
            verify(!button(view,"Run Codex").enabled)
            verify(findChild(view, "figure").raised)
            let deny = button(view,"Deny")
            tryCompare(deny,"visible",true)
            deny.forceActiveFocus()
            keyClick(Qt.Key_Space)
            compare(fake.decision,"a:no")
            verify(!findChild(view, "figure").raised)
            verify(!command.visible)
            verify(!button(view,"Allow once").visible)
            verify(!button(view,"Start without rules").visible)
            fake.state = {owner: "Codex", status: "Project rules cannot be delivered", unguided: true}
            verify(waitForRendering(view))
            mouseClick(button(view,"Start without rules"))
            compare(fake.decision,"unguided")
            verify(!button(view,"Start without rules").visible)
            fake.busy = false
            fake.state = {history:"Outcome unknown"}
            verify(!button(view,"Confirm match").visible)
            fake.state = {evidence:"check1",output:"SF-123"}
            verify(waitForRendering(view))
            mouseClick(button(view,"Confirm match"))
            compare(fake.decision,"check1")
        }
    }
}
