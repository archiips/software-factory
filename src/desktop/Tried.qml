pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: tried
    required property var job
    property bool busy: false
    property bool untaught: false
    readonly property var seen: job?.phase === 3 ? job.tried ?? ({}) : ({})
    readonly property var items: seen.items ?? []
    readonly property var untested: seen.untested ?? []
    readonly property bool failed: seen.result === 1
    readonly property bool open: job?.ending === 1 && job?.standing !== "checking"
    signal excused
    signal again
    spacing: 6
    readonly property bool unknown: untaught && open && items.length === 0 && !seen.note && !!job?.maker && !job.paths.every(path => path.startsWith(".factory") || /\.(md|txt)$/.test(path))
    visible: items.length > 0 || !!seen.note || unknown
    Theme { id: theme }
    Copy { topPadding: 4; font.weight: Font.Medium; text: "Tried like a user" }
    Copy { objectName: "triedNote"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: tried.seen.result === 0 ? "" : tried.seen.note ?? "" }
    Copy { objectName: "unknown"; visible: tried.unknown; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "Nobody has tried this yet. The app doesn't know how to start this project." }
    Copy { objectName: "triedGap"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: tried.seen.gap ?? "" }
    Repeater {
        model: tried.items.length
        Rectangle {
            id: row
            required property int index
            readonly property var entry: tried.items[index] ?? ({ title: "", result: 2, step: "", note: "", complaints: [], picture: "" })
            property bool large: false
            objectName: "tried" + index
            width: tried.width
            height: Math.max(words.height, large ? 0 : shot.height) + (large ? shot.y - words.y - words.height + shot.height : 0) + 18
            radius: 14
            color: entry.result === 1 ? tried.failed ? theme.dangerTint : theme.attentionTint : theme.page
            Column {
                id: words
                x: 14
                y: 9
                width: parent.width - 28 - (shot.visible && !row.large ? shot.width + 12 : 0)
                spacing: 2
                Copy { width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: row.entry.title }
                Copy { objectName: "triedResult" + row.index; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: row.entry.result === 0 ? theme.quiet : tried.failed && row.entry.result === 1 ? theme.danger : theme.attention; text: row.entry.result === 0 ? row.entry.earlier ? "Works, and looks different now" : "Works" : row.entry.result === 1 ? "Doesn't work" : row.entry.by ? "Not sure" : row.entry.result === 8 ? row.entry.note ? "Not from this job" : "No longer checked" : "Not tried" }
                Copy { objectName: "triedWhy" + row.index; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: (row.entry.step ? "At this step: " + row.entry.step + ". " : "") + row.entry.note }
                Copy { objectName: "triedChange" + row.index; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.attention; text: row.entry.change ?? "" }
                Copy { visible: row.entry.complaints.length > 0; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "The page had an error: " + (row.entry.complaints[0] ?? "") }
                Rectangle {
                    objectName: "printout" + row.index
                    visible: !!row.entry.printed
                    width: parent.width
                    height: visible ? printed.height + 16 : 0
                    radius: 8
                    color: theme.panel
                    border.color: theme.line
                    Accessible.role: Accessible.StaticText
                    Accessible.name: "It printed: " + (row.entry.printed ?? "")
                    Copy { id: printed; x: 10; y: 8; width: parent.width - 20; code: true; wrapMode: Text.WrapAnywhere; maximumLineCount: 8; elide: Text.ElideRight; text: row.entry.printed ?? "" }
                }
            }
            Copy { objectName: "before" + row.index; visible: past.visible; x: past.x; y: words.y + words.height + 10; font.pixelSize: 13; color: theme.quiet; text: "Before" }
            Copy { visible: past.visible; x: shot.x; y: words.y + words.height + 10; font.pixelSize: 13; color: theme.quiet; text: "Now" }
            Rectangle {
                id: past
                objectName: "past" + row.index
                visible: row.large && !!row.entry.earlier
                x: 14
                y: shot.y
                width: (row.width - 40) / 2
                height: visible ? Math.round(width * (old.implicitWidth > 0 ? old.implicitHeight / old.implicitWidth : 0.625)) : 0
                radius: 8
                color: theme.panel
                border.color: theme.line
                Accessible.role: Accessible.Graphic
                Accessible.name: "How it looked before: " + row.entry.title
                Image { id: old; anchors.fill: parent; anchors.margins: 2; asynchronous: true; mipmap: true; fillMode: Image.PreserveAspectFit; sourceSize.width: 1280; source: row.entry.earlier ? "file://" + encodeURI(row.entry.earlier) : "" }
            }
            Rectangle {
                id: shot
                objectName: "shot" + row.index
                visible: row.entry.picture !== ""
                anchors.right: parent.right
                anchors.rightMargin: 14
                y: row.large ? words.y + words.height + (past.visible ? 32 : 10) : 9
                width: past.visible ? past.width : row.large ? row.width - 28 : 112
                height: visible ? Math.round(width * (image.implicitWidth > 0 ? image.implicitHeight / image.implicitWidth : 0.625)) : 0
                radius: 8
                color: theme.panel
                border.width: activeFocus ? 2 : 1
                border.color: activeFocus ? theme.focusRing : theme.line
                activeFocusOnTab: visible
                Accessible.role: Accessible.Button
                Accessible.name: (row.large ? "Make the picture smaller: " : "Make the picture larger: ") + row.entry.title
                Accessible.onPressAction: row.large = !row.large
                Keys.onReturnPressed: row.large = !row.large
                Keys.onSpacePressed: row.large = !row.large
                Image { id: image; anchors.fill: parent; anchors.margins: 2; asynchronous: true; mipmap: true; fillMode: Image.PreserveAspectFit; sourceSize.width: 1280; source: row.entry.picture ? "file://" + encodeURI(row.entry.picture) : "" }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: row.large = !row.large }
            }
        }
    }
    Copy { objectName: "untested"; visible: tried.untested.length > 0; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "Not tried: " + tried.untested.join(" ") }
    Flow {
        width: parent.width
        spacing: 14
        visible: tried.open && !!tried.job?.maker && (tried.seen.result !== 0 || !!tried.seen.gap)
        Link { objectName: "excuse"; visible: tried.failed; enabled: !tried.busy; text: "It's fine like this"; onClicked: tried.excused() }
        Link { objectName: "tryAgain"; visible: tried.seen.result !== 8; enabled: !tried.busy; text: "Try it again"; onClicked: tried.again() }
    }
}
