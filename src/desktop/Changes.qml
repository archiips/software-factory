pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: panel
    property var files: []
    property int current: 0
    property bool askable: false
    property bool busy: false
    property string folder: ""
    property int asked: -1
    readonly property var file: files[current] ?? ({ file: "", lines: [] })
    readonly property var lines: file.lines ?? []
    signal wished(string words)
    signal edited(string path)
    signal closed
    function leaf(path: string): string {
        return path.split("/").pop()
    }
    function about(line: var): string {
        return (line.kind === "-" ? "removed line " : "line ") + line.at + " of " + file.file
    }
    onCurrentChanged: { asked = -1; rows.positionViewAtBeginning() }
    Keys.onEscapePressed: asked >= 0 ? asked = -1 : closed()
    Theme { id: theme }
    Rectangle { anchors.fill: parent; color: theme.veil; MouseArea { objectName: "veil"; anchors.fill: parent; hoverEnabled: true; onClicked: panel.closed(); onWheel: wheel => { wheel.accepted = true } } }
    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 12
        width: Math.min(780, parent.width - 80)
        radius: 22
        color: theme.panel
        border.color: theme.line
        Accessible.role: Accessible.Pane
        Accessible.name: "Changes in " + panel.file.file
        MouseArea { objectName: "card"; anchors.fill: parent; hoverEnabled: true }
        ListView {
            id: names
            objectName: "names"
            x: 16
            y: 16
            width: parent.width - 76
            height: 34
            orientation: ListView.Horizontal
            spacing: 4
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            currentIndex: panel.current
            model: panel.files.length
            delegate: Chip {
                required property int index
                objectName: "name" + index
                text: panel.leaf(panel.files[index]?.file ?? "")
                checked: panel.current === index
                Accessible.name: panel.files[index]?.file ?? ""
                onClicked: panel.current = index
            }
        }
        Glyph { objectName: "shut"; focus: true; anchors.right: parent.right; anchors.rightMargin: 14; y: 14; text: "Close"; drawing: "M5 5l10 10 M15 5l-10 10"; onClicked: panel.closed() }
        Copy { id: where; objectName: "where"; x: 20; y: 60; width: parent.width - 40; elide: Text.ElideMiddle; font.pixelSize: 13; color: theme.quiet; text: [panel.file.file.includes("/") ? panel.file.file : "", panel.file.made ? "new file" : panel.file.gone ? "removed" : "", panel.file.added ? panel.file.added + " added" : "", panel.file.removed && !panel.file.gone ? panel.file.removed + " removed" : ""].filter(part => part).join(", ") }
        Copy {
            objectName: "unseen"
            visible: text !== ""
            x: 20
            y: 100
            width: parent.width - 40
            wrapMode: Text.WordWrap
            color: theme.quiet
            text: panel.file.guarded ? "This file can hold passwords or keys, so its lines stay hidden." : panel.file.unreadable ? "This isn't a text file, so there are no lines to show." : panel.lines.length === 0 ? "This file is empty, or only its settings changed." : ""
        }
        ListView {
            id: rows
            objectName: "rows"
            x: 1
            y: 90
            width: parent.width - 2
            height: foot.y - y
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            keyNavigationEnabled: true
            model: panel.lines.length
            Accessible.role: Accessible.List
            Accessible.name: panel.askable ? "Lines. Press Return to ask for a change." : "Lines"
            Keys.onReturnPressed: if (currentItem) (currentItem as Entry).choose()
            delegate: Entry {}
        }
        component Entry: Item {
            id: row
            required property int index
            readonly property var line: panel.lines[index] ?? ({ kind: " ", at: 0, text: "" })
            readonly property bool chosen: panel.asked === index
            function choose(): void {
                if (panel.askable && line.kind !== "~")
                    panel.asked = chosen ? -1 : index
            }
            objectName: "line" + index
            width: ListView.view.width
            height: bar.height + (box.active ? 120 : 0)
            Accessible.role: Accessible.ListItem
            Accessible.name: line.kind === "~" ? "Some lines left out" : (line.kind === "+" ? "Added, " : line.kind === "-" ? "Removed, " : "") + "line " + line.at + ": " + line.text
            Accessible.onPressAction: choose()
            Rectangle {
                id: bar
                width: parent.width
                height: row.line.kind === "~" ? 20 : Math.max(24, words.implicitHeight + 8)
                color: row.line.kind === "+" ? theme.dark ? "#1e3a30" : "#e6f6ee" : row.line.kind === "-" ? theme.dangerTint : "transparent"
                Rectangle { anchors.fill: parent; visible: panel.askable && (hover.hovered || rows.activeFocus && row.ListView.isCurrentItem); color: "transparent"; border.width: 2; border.color: Qt.alpha(theme.focusRing, 0.5) }
                Copy { visible: row.line.kind === "~"; x: 68; anchors.verticalCenter: parent.verticalCenter; code: true; color: theme.quiet; text: "⋯" }
                Copy { visible: row.line.kind !== "~"; x: 8; width: 36; y: 4; horizontalAlignment: Text.AlignRight; code: true; color: theme.quiet; text: row.line.at }
                Copy { x: 52; y: 4; code: true; text: row.line.kind === "-" ? "−" : row.line.kind === "+" ? "+" : "" }
                Copy { id: words; visible: row.line.kind !== "~"; x: 68; y: 4; width: parent.width - 84; code: true; wrapMode: Text.WrapAnywhere; text: row.line.text }
                HoverHandler { id: hover; cursorShape: panel.askable && row.line.kind !== "~" ? Qt.PointingHandCursor : Qt.ArrowCursor }
                TapHandler { onTapped: { rows.currentIndex = row.index; row.choose() } }
            }
            Loader {
                id: box
                active: row.chosen
                x: 52
                y: bar.height + 8
                width: parent.width - 72
                sourceComponent: Plea {
                    about: panel.about(row.line)
                    busy: panel.busy
                    onClosed: { panel.asked = -1; rows.forceActiveFocus() }
                    onSent: words => { panel.asked = -1; panel.wished("In " + panel.about(row.line) + " (" + row.line.text.trim().slice(0, 120) + "): " + words) }
                }
            }
        }
        Item {
            id: foot
            width: parent.width
            height: 62
            anchors.bottom: parent.bottom
            Rectangle { x: 1; width: parent.width - 2; height: 1; color: theme.line }
            Copy { objectName: "hint"; x: 20; anchors.verticalCenter: parent.verticalCenter; width: edit.x - 32; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: panel.file.cut ? "This file is long, so only the first part is shown." : panel.askable ? "Click a line to ask for a change." : "" }
            Pill { id: edit; objectName: "edit"; visible: panel.askable && panel.folder !== "" && !panel.file.gone; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; height: 38; text: "Edit it yourself"; onClicked: panel.edited(panel.folder + "/" + panel.file.file) }
        }
    }
}
