pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: sheet
    required property var task
    readonly property var proof: task?.proof ?? null
    readonly property bool old: proof !== null && proof.revision !== proof.current
    signal closed
    signal visited(string project, int rule)
    implicitHeight: head.height + list.contentHeight + 76
    Accessible.role: Accessible.Dialog
    Accessible.name: "Proof for " + (task?.job ?? "")
    Theme { id: theme }
    Words { id: words }
    Column {
        id: head
        width: parent.width
        spacing: 4
        Copy { objectName: "verdict"; width: parent.width; title: true; font.pixelSize: 26; wrapMode: Text.WordWrap; text: words.verdict(sheet.proof) }
        Copy { width: parent.width; elide: Text.ElideRight; font.weight: Font.Medium; text: (sheet.task?.job ?? "") + ", " + (sheet.task?.status ?? "").toLowerCase() }
        Copy {
            objectName: "version"
            width: parent.width
            wrapMode: Text.WordWrap
            font.pixelSize: 13
            color: theme.quiet
            bottomPadding: 10
            text: (sheet.proof?.project ?? "") + " rules, version " + (sheet.proof?.revision ?? 0) + "." + (sheet.old ? " Version " + sheet.proof?.current + " is in use now, but this task keeps the rules it started with." : "")
        }
    }
    ListView {
        id: list
        objectName: "obligations"
        y: head.height
        width: parent.width
        height: parent.height - y - 60
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        focus: true
        model: sheet.proof?.rules ?? []
        Keys.onReturnPressed: sheet.visited(sheet.proof.projectId, sheet.proof.rules[currentIndex].rule)
        Component.onCompleted: currentIndex = Math.max(0, (sheet.proof?.rules ?? []).findIndex(entry => entry.rule === sheet.proof.next))
        delegate: Rectangle {
            id: line
            required property int index
            required property var modelData
            readonly property bool guided: modelData.mode === 1
            readonly property string result: guided ? "Advice only" : modelData.check === 0 ? "Nothing checks this" : words.results[modelData.result]
            readonly property string detail: guided ? "Agents are told about it" : words.modes[modelData.mode] + ", " + words.checks[modelData.check].toLowerCase()
            objectName: "obligation" + modelData.rule
            width: list.width
            height: 50
            radius: 12
            color: ListView.isCurrentItem ? theme.picked : over.hovered ? theme.floor : "transparent"
            border.width: ListView.isCurrentItem && list.activeFocus ? 2 : 0
            border.color: theme.focusRing
            Accessible.role: Accessible.ListItem
            Accessible.name: words.rules[modelData.rule] + ", " + result + ", " + detail + (modelData.source ? ", " + modelData.source : "")
            Copy { x: 12; anchors.bottom: parent.verticalCenter; width: outcome.x - 24; elide: Text.ElideRight; font.weight: Font.Medium; text: words.rules[line.modelData.rule] }
            Copy { x: 12; anchors.top: parent.verticalCenter; width: outcome.x - 24; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: line.detail }
            Copy { id: outcome; anchors.right: parent.right; anchors.rightMargin: 12; anchors.bottom: line.modelData.source ? parent.verticalCenter : undefined; anchors.verticalCenter: line.modelData.source ? undefined : parent.verticalCenter; font.pixelSize: 13; font.weight: Font.Medium; text: line.result; color: line.guided || line.modelData.result === 0 ? theme.quiet : line.modelData.mode === 3 && line.modelData.result === 1 ? theme.danger : theme.attention }
            Copy { anchors.right: outcome.right; anchors.top: parent.verticalCenter; font.pixelSize: 13; color: theme.quiet; text: line.modelData.source }
            HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: { list.currentIndex = line.index; list.forceActiveFocus() } }
        }
    }
    Row {
        anchors.bottom: parent.bottom
        spacing: 10
        Pill { objectName: "closeProof"; primary: true; text: "Done"; onClicked: sheet.closed() }
        Pill { objectName: "visit"; text: "Open this rule"; enabled: list.count > 0; onClicked: sheet.visited(sheet.proof.projectId, sheet.proof.rules[list.currentIndex].rule) }
    }
}
