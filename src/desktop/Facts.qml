pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: facts
    property var task: null
    property bool full: true
    readonly property var lines: !task ? [] : [
        ["Status", task.status, true],
        ["Project", task.project, false],
        ["Agent", task.provider, true],
        ["Session", "#" + task.identity, true],
        ["Approvals", task.decisions ? "Supported, off here" : "Not supported", false],
        ["Checks", "None recorded", false]
    ].filter(line => full || !line[2])
    spacing: 1
    Theme { id: theme }
    Repeater {
        model: facts.lines
        Item {
            id: line
            required property var modelData
            width: facts.width
            height: 21
            Copy { width: 80; text: line.modelData[0]; font.pixelSize: 13; color: theme.quiet }
            Copy { objectName: "fact " + line.modelData[0]; x: 84; width: parent.width - x; elide: Text.ElideRight; text: line.modelData[1]; font.pixelSize: 13; font.weight: Font.Medium }
        }
    }
}
