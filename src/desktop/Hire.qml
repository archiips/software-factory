pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property string project
    required property var makers
    property var picked: []
    readonly property var before: makers.filter(maker => maker.allowed).map(maker => maker.id)
    readonly property var chosen: makers.filter(maker => picked.includes(maker.id))
    readonly property bool same: before.length === picked.length && before.every(id => picked.includes(id))
    signal closed
    signal agreed(var ids)
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "Who may work on " + project
    function free(maker: var): bool {
        return maker.allowed || maker.fit === "ready" || maker.fit === "checking"
    }
    function toggle(id: string): void {
        picked = picked.includes(id) ? picked.filter(one => one !== id) : picked.concat([id])
    }
    function both(key: string): string {
        return chosen.map(maker => maker[key]).join(" and ")
    }
    Component.onCompleted: {
        const open = makers.filter(maker => free(maker))
        picked = before.length ? before : open.length === 1 ? [open[0].id] : []
    }
    Theme { id: theme }
    Column {
        id: body
        width: parent.width
        spacing: 12
        Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: "Who may work on " + page.project + "?" }
        Repeater {
            model: page.makers.length
            AbstractButton {
                id: row
                required property int index
                readonly property var maker: page.makers[index] ?? ({ id: "", name: "", company: "", fit: "ready", about: "", allowed: false })
                objectName: "pick" + maker.id
                width: body.width
                height: label.height + 28
                padding: 0
                focus: index === 0
                enabled: page.free(maker)
                checked: page.picked.includes(maker.id)
                Accessible.role: Accessible.CheckBox
                Accessible.name: maker.name + " by " + maker.company + (maker.about ? ", " + maker.about : "")
                Accessible.checkable: true
                Accessible.checked: checked
                Keys.onReturnPressed: clicked()
                onClicked: page.toggle(maker.id)
                background: Rectangle { radius: 16; color: row.checked ? theme.picked : row.hovered ? theme.floor : "transparent"; border.width: row.visualFocus ? 2 : 1; border.color: row.visualFocus ? theme.focusRing : row.checked ? theme.ink : theme.line }
                contentItem: Item {
                    Rectangle {
                        x: 16
                        anchors.verticalCenter: parent.verticalCenter
                        width: 20
                        height: 20
                        radius: 7
                        opacity: row.enabled ? 1 : 0.4
                        color: row.checked ? theme.ink : "transparent"
                        border.color: row.checked ? theme.ink : theme.quiet
                        Copy { anchors.centerIn: parent; visible: row.checked; font.pixelSize: 13; color: theme.panel; text: "✓" }
                    }
                    Column {
                        id: label
                        x: 50
                        y: 14
                        width: parent.width - 66
                        spacing: 2
                        Copy { width: parent.width; opacity: row.enabled ? 1 : 0.6; font.weight: Font.Medium; text: row.maker.name }
                        Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: row.maker.about && row.maker.fit !== "checking" ? theme.attention : theme.quiet; text: row.maker.about || "By " + row.maker.company }
                    }
                }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
        Copy {
            objectName: "sent"
            width: parent.width
            wrapMode: Text.WordWrap
            color: theme.quiet
            text: page.chosen.length ? "This project's code is sent to " + page.both("company") + ". It uses your own " + page.both("name") + (page.chosen.length === 1 ? " account and counts toward its limits." : " accounts and counts toward their limits.") : page.before.length ? "Nobody can work here. Bots that are working now will pause." : "Pick one or both. You can change this whenever you like."
        }
        Copy { visible: page.chosen.length > 1; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: "One does the work and the other checks it. If one runs out, the other can take over." }
        Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: "Bots work in copies, with no internet. They can't open .env files or anything else on this Mac." }
        Row {
            topPadding: 6
            spacing: 10
            Pill { objectName: "agree"; primary: true; enabled: !page.same; text: page.chosen.length ? "Allow " + page.both("name") : page.before.length ? "Take back permission" : "Allow"; onClicked: page.agreed(page.picked) }
            Pill { objectName: "decline"; text: page.before.length ? "Cancel" : "Not now"; onClicked: page.closed() }
        }
    }
}
