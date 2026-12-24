pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: list
    required property var steps
    readonly property var lines: steps.length ? steps : [{action: "", expected: ""}]
    signal edited(var steps)
    spacing: 6
    function change(at: int, key: string, text: string) {
        const next = lines.map(step => ({action: step.action, expected: step.expected}))
        if (next[at][key] === text)
            return
        next[at][key] = text
        edited(next)
    }
    function remove(at: int) {
        edited(lines.filter((_, i) => i !== at))
    }
    Theme { id: theme }
    Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "Write what to do and what you should see. \"Looks good\" isn't enough." }
    Copy { objectName: "pending"; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: "You can write steps now, but ticking them off isn't built yet. If you require this, work will keep waiting." }
    Repeater {
        model: list.lines.length
        Item {
            id: line
            required property int index
            readonly property var step: list.lines[index] ?? ({action: "", expected: ""})
            width: list.width
            height: 78
            Field { objectName: "action" + line.index; width: parent.width - 34; placeholderText: "Do this"; text: line.step.action; onEditingFinished: list.change(line.index, "action", text) }
            Field { objectName: "expected" + line.index; y: 39; width: parent.width - 34; placeholderText: "Expect this"; text: line.step.expected; onEditingFinished: list.change(line.index, "expected", text) }
            Glyph { anchors.right: parent.right; anchors.rightMargin: -6; y: 0; enabled: list.lines.length > 1 || line.step.action || line.step.expected; text: "Remove step"; drawing: "M6 6l8 8 M14 6l-8 8"; onClicked: list.remove(line.index) }
        }
    }
    Chip { objectName: "more"; toggles: false; enabled: list.lines.length < 20; text: "+ Add step"; onClicked: list.edited(list.lines.concat([{action: "", expected: ""}])) }
}
