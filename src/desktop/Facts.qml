pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Column {
    id: facts
    property var task: null
    property bool full: true
    signal opened
    readonly property var proof: task?.proof ?? null
    readonly property var lines: !task ? [] : task.role ? [["Status", task.status, true], ["Project", task.project, false], ["Bot", task.role, true]].filter(line => full || !line[2]) : [
        ["Status", task.status, true],
        ["Project", task.project, false],
        ["Agent", task.provider, true],
        ["Session", "#" + task.identity, true],
        ["Answer", task.tone !== 0 ? "" : task.decisions ? "Here in the app" : "In " + task.provider + "'s own app", false],
        proof ? ["Proof", words.verdict(proof), false] : ["Checks", "None recorded", false],
        ["To do", proof?.ended && proof.next >= 0 ? words.next(proof) : "", false]
    ].filter(line => line[1] && (full || !line[2]))
    spacing: 1
    Theme { id: theme }
    Words { id: words }
    Repeater {
        model: facts.lines.length
        Item {
            id: line
            required property int index
            readonly property var entry: facts.lines[index] ?? ["", ""]
            readonly property bool opens: entry[0] === "Proof"
            width: facts.width
            height: 21
            Copy { width: 80; text: line.entry[0]; font.pixelSize: 13; color: theme.quiet }
            Copy { objectName: "fact " + line.entry[0]; x: 84; width: parent.width - x; elide: Text.ElideRight; text: line.entry[1]; font.pixelSize: 13; font.weight: Font.Medium; font.underline: line.opens; color: line.opens && facts.proof.verdict === 1 ? theme.danger : theme.ink }
            AbstractButton {
                id: link
                objectName: "proof"
                visible: line.opens
                x: 78
                width: parent.width - x
                height: parent.height
                Accessible.name: "Proof: " + line.entry[1] + ". Show details"
                Keys.onReturnPressed: clicked()
                onClicked: facts.opened()
                background: Rectangle { radius: 7; color: "transparent"; border.width: link.visualFocus ? 2 : 0; border.color: theme.focusRing }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }
}
