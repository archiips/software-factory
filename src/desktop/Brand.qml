pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property var jobs
    readonly property var brand: jobs.state.brand ?? ({})
    readonly property var files: brand.files ?? []
    readonly property var found: brand.found ?? ({})
    readonly property var spare: (found.files ?? []).filter(path => !files.some(file => file.name === path.split("/").pop()))
    signal closed
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "Brand"
    function done(): void {
        if (notes.text.trim() !== (brand.notes ?? ""))
            jobs.describe(notes.text)
        closed()
    }
    Keys.onEscapePressed: done()
    Component.onCompleted: jobs.spot()
    Theme { id: theme }
    DropArea { anchors.fill: parent; onDropped: drop => { if (drop.hasUrls) { page.jobs.attach(drop.urls, true); drop.accept() } } }
    Loader {
        id: opener
        active: false
        source: "Opener.qml"
        Connections {
            target: opener.item
            ignoreUnknownSignals: true
            function onChosen(files: var) { page.jobs.attach(files, true); opener.active = false }
            function onDismissed() { opener.active = false }
        }
    }
    Scroller {
        width: parent.width
        height: parent.height
        contentHeight: body.height
        Column {
            id: body
            width: parent.width
            spacing: 12
            Copy { title: true; font.pixelSize: 26; width: parent.width; elide: Text.ElideRight; text: "The " + (page.jobs.state.project?.name ?? "") + " brand" }
            Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: "Optional. Bots match it." }
            Clips { objectName: "looks"; width: parent.width; files: page.files; onRemoved: id => page.jobs.detach(id) }
            Link { objectName: "addLook"; text: page.files.length ? "Add more files" : "Add a logo, pictures or fonts"; onClicked: opener.active = true }
            Row {
                visible: page.spare.length > 0
                spacing: 10
                Copy { anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 13; color: theme.quiet; text: "Found: " + page.spare.map(path => path.split("/").pop()).join(", ") }
                Link { objectName: "useFound"; anchors.verticalCenter: parent.verticalCenter; text: page.spare.length === 1 ? "Add it" : "Add them"; onClicked: page.jobs.attach(page.spare.map(path => "file://" + path.split("/").map(encodeURIComponent).join("/")), true) }
            }
            Lines { id: notes; objectName: "style"; width: parent.width; height: 96; most: 2000; placeholderText: "Colors, fonts, how it should sound"; Component.onCompleted: text = page.brand.notes ?? "" }
            Row {
                visible: (page.found.colors ?? []).length > 0 && !notes.text.includes(page.found.colors[0].value)
                spacing: 8
                Repeater {
                    model: page.found.colors ?? []
                    Rectangle {
                        required property var modelData
                        anchors.verticalCenter: parent?.verticalCenter
                        width: 22
                        height: 22
                        radius: 11
                        color: modelData.value
                        border.color: theme.line
                        Accessible.role: Accessible.StaticText
                        Accessible.name: modelData.name + ", " + modelData.value
                    }
                }
                Link { objectName: "useColors"; anchors.verticalCenter: parent.verticalCenter; text: "Use this project's colors"; onClicked: notes.text = (notes.text.trim() ? notes.text.trim() + "\n" : "") + "Colors: " + page.found.colors.map(one => one.name + " " + one.value).join(", ") + "." }
            }
            Copy { objectName: "refused"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: theme.attention; text: page.jobs.state.clipped ?? "" }
            Pill { objectName: "branded"; primary: true; text: "Done"; onClicked: page.done() }
        }
    }
}
