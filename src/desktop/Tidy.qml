pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property var jobs
    readonly property var copies: jobs.state.copies ?? ({})
    readonly property var asks: copies.asks ?? []
    readonly property int safe: copies.safe ?? 0
    property string sure: ""
    signal closed
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "Tidy up old copies"
    function size(bytes: real): string {
        return bytes < 1000 ? "less than 1 KB" : bytes < 1e6 ? Math.round(bytes / 1e3) + " KB" : bytes < 1e9 ? Math.round(bytes / 1e6) + " MB" : (bytes / 1e9).toFixed(1) + " GB"
    }
    function many(count: int): string {
        return count + (count === 1 ? " copy" : " copies")
    }
    Component.onCompleted: jobs.browse()
    Theme { id: theme }
    Column {
        id: body
        width: parent.width
        spacing: 12
        Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: "Tidy up old copies" }
        Copy {
            objectName: "summary"
            width: parent.width
            wrapMode: Text.WordWrap
            color: theme.quiet
            text: !page.copies.looked ? "Looking through old copies." : !page.safe && !page.asks.length ? "All tidy. Nothing is left over from finished jobs." : "Bots leave a copy behind after each job." + (page.copies.total ? " These use " + page.size(page.copies.total) + "." : " These take up almost no space.")
        }
        Copy { objectName: "hiccup"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: theme.attention; text: page.copies.looked ? page.jobs.state.trouble ?? "" : "" }
        Column {
            visible: page.safe > 0
            width: parent.width
            spacing: 10
            Copy { objectName: "safe"; width: parent.width; wrapMode: Text.WordWrap; text: page.many(page.safe) + (page.safe === 1 ? " is" : " are") + " safe to remove. Nothing in " + (page.safe === 1 ? "it" : "them") + " would be lost." }
            Pill { objectName: "clear"; primary: page.sure === ""; focus: true; enabled: !page.jobs.busy; text: "Remove " + page.many(page.safe); onClicked: { page.sure = ""; page.jobs.clear() } }
        }
        Copy { visible: page.asks.length > 0; topPadding: 6; width: parent.width; wrapMode: Text.WordWrap; text: page.asks.length === 1 ? "This one needs your OK." : "These need your OK, one at a time." }
        ListView {
            objectName: "asks"
            visible: page.asks.length > 0
            width: parent.width
            height: Math.min(264, contentHeight)
            clip: true
            spacing: 6
            boundsBehavior: Flickable.StopAtBounds
            model: page.asks.length
            delegate: Rectangle {
                id: row
                required property int index
                readonly property var copy: page.asks[index] ?? ({ id: "", title: "", about: "", bytes: 0, folder: "", stuck: true, seal: "" })
                readonly property bool asking: page.sure === copy.seal && copy.seal !== ""
                objectName: "copy" + copy.id
                width: ListView.view.width
                height: words.height + 24
                radius: 16
                color: "transparent"
                border.color: asking ? theme.ink : theme.line
                Column {
                    id: words
                    x: 16
                    y: 12
                    width: parent.width - 32
                    spacing: 4
                    Copy { width: parent.width; elide: Text.ElideRight; font.weight: Font.Medium; text: row.copy.title }
                    Copy { width: parent.width; wrapMode: Text.WrapAtWordBoundaryOrAnywhere; font.pixelSize: 13; color: theme.quiet; text: row.copy.about + (row.copy.folder ? " " + page.size(row.copy.bytes).replace(/^l/, "L") + "." : "") }
                    Row {
                        spacing: 14
                        visible: !row.asking
                        Link { objectName: "remove" + row.copy.id; visible: !row.copy.stuck; enabled: !page.jobs.busy; text: "Remove"; Accessible.name: "Remove the copy of " + row.copy.title; onClicked: page.sure = row.copy.seal }
                        Link { visible: row.copy.folder !== ""; text: "Show in Finder"; onClicked: Qt.openUrlExternally("file://" + row.copy.folder.split("/").map(encodeURIComponent).join("/")) }
                    }
                    Row {
                        visible: row.asking
                        topPadding: 4
                        spacing: 8
                        Pill { objectName: "sure" + row.copy.id; height: 34; primary: true; enabled: !page.jobs.busy; text: "Delete for good"; onClicked: { page.sure = ""; page.jobs.discard(row.copy.id, row.copy.seal) } }
                        Pill { objectName: "keep" + row.copy.id; height: 34; text: "Keep it"; onClicked: page.sure = "" }
                    }
                }
            }
        }
        Pill { objectName: "close"; text: "Done"; focus: page.safe === 0; onClicked: page.closed() }
    }
}
