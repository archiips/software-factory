pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property var jobs
    readonly property var update: jobs.state.update ?? ({})
    signal closed
    signal visited(int job)
    implicitHeight: 420
    Accessible.role: Accessible.Dialog
    Accessible.name: "How's it going?"
    Component.onCompleted: jobs.report()
    Theme { id: theme }
    Words { id: words }
    Column {
        id: top
        width: parent.width
        spacing: 6
        Copy { title: true; font.pixelSize: 26; text: "How's it going?" }
        Copy { width: parent.width; wrapMode: Text.WordWrap; color: page.update.trouble ? theme.attention : theme.quiet; text: page.update.trouble || (page.update.thinking || !page.update.claims ? "Chief is looking at every open job." : "What needs you comes first. Pick one to open it.") }
    }
    ListView {
        id: claims
        objectName: "claims"
        x: -12
        y: top.height + 12
        width: parent.width + 24
        height: gaps.y - y - 6
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: page.update.claims ?? []
        delegate: AbstractButton {
            id: claim
            required property int index
            required property var modelData
            objectName: "claim" + modelData.job
            width: claims.width
            height: said.height + 34
            Accessible.name: modelData.text + " Open " + modelData.title
            Keys.onReturnPressed: clicked()
            onClicked: page.visited(modelData.job)
            background: Rectangle { radius: 12; color: claim.hovered ? theme.floor : "transparent"; border.width: claim.visualFocus ? 2 : 0; border.color: theme.focusRing }
            contentItem: Item {
                Copy { id: said; x: 12; y: 6; width: parent.width - 24; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: claim.modelData.text }
                Copy { x: 12; anchors.top: said.bottom; width: parent.width - 24; elide: Text.ElideRight; font.pixelSize: 13; font.underline: true; color: theme.quiet; text: claim.modelData.title + (claim.modelData.rule === undefined ? "" : ", " + words.rules[claim.modelData.rule].toLowerCase()) }
            }
            HoverHandler { cursorShape: Qt.PointingHandCursor }
        }
    }
    Copy {
        id: gaps
        objectName: "gaps"
        anchors.bottom: choices.top
        anchors.bottomMargin: text ? 10 : 4
        width: parent.width
        wrapMode: Text.WordWrap
        font.pixelSize: 13
        color: theme.quiet
        text: [page.update.old ? "Some of this has changed since. Ask again." : "", page.update.dropped ? "Hidden: " + page.update.dropped + (page.update.dropped === 1 ? " claim" : " claims") + " with nothing to back it up." : ""].filter(line => line).join(" ")
    }
    Row {
        id: choices
        anchors.bottom: parent.bottom
        spacing: 10
        Pill { objectName: "done"; primary: true; focus: true; text: "Close"; onClicked: page.closed() }
        Pill { objectName: "report"; enabled: !page.jobs.busy && !page.update.thinking; text: "Ask again"; onClicked: page.jobs.report() }
    }
}
