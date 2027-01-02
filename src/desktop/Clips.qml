pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Flow {
    id: strip
    property var files: []
    readonly property var glyphs: ({ video: "Video", sound: "Sound", document: "Document", font: "Font" })
    signal removed(string id)
    visible: files.length > 0
    spacing: 8
    Theme { id: theme }
    Repeater {
        model: strip.files.length
        Rectangle {
            id: clip
            required property int index
            readonly property var file: strip.files[index] ?? ({ id: "", name: "" })
            objectName: "clip" + index
            width: strip.files.length > 2 ? Math.floor((strip.width - 16) / 3) : Math.min(strip.width, 250)
            height: 56
            radius: 14
            color: theme.panel
            border.color: theme.line
            Accessible.role: Accessible.ListItem
            Accessible.name: clip.file.name + ", " + about.text
            Rectangle {
                id: frame
                x: 8
                y: 8
                width: 40
                height: 40
                radius: 9
                color: theme.floor
                clip: true
                Image { anchors.fill: parent; visible: source.toString() !== ""; source: clip.file.face ?? ""; sourceSize: Qt.size(96, 96); fillMode: Image.PreserveAspectCrop; asynchronous: true }
                Copy { anchors.centerIn: parent; visible: !clip.file.face; text: clip.file.busy ? "\u2026" : clip.file.kind === "font" ? "Aa" : clip.file.kind === "sound" ? "\u266a" : "\u2261"; font.pixelSize: 18; color: theme.quiet }
            }
            Copy { x: 58; anchors.bottom: parent.verticalCenter; width: cross.x - x - 4; elide: Text.ElideMiddle; font.pixelSize: 13; font.weight: Font.Medium; text: clip.file.name }
            Copy { id: about; x: 58; anchors.top: parent.verticalCenter; width: cross.x - x - 4; elide: Text.ElideRight; font.pixelSize: 12; color: theme.quiet; text: clip.file.busy ? "Reading it" : clip.file.note || (strip.glyphs[clip.file.kind] ?? "Picture") }
            AbstractButton {
                id: cross
                objectName: "unclip" + clip.index
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                width: 30
                height: 30
                activeFocusOnTab: true
                Accessible.name: "Remove " + clip.file.name
                Keys.onReturnPressed: clicked()
                onClicked: strip.removed(clip.file.id)
                background: Rectangle { radius: 15; color: cross.hovered ? theme.floor : "transparent"; border.width: cross.visualFocus ? 2 : 0; border.color: theme.focusRing }
                contentItem: Copy { text: "\u00d7"; font.pixelSize: 18; color: theme.quiet; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }
}
