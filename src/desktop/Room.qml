pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: room
    required property var tasks
    required property int current
    signal chosen(int index)
    readonly property int columns: tasks.length > 6 ? 5 : 3
    readonly property int lines: Math.max(2, Math.ceil(tasks.length / columns))
    readonly property real cellWidth: (width - 24) / columns
    readonly property real cellHeight: (height - 20) / lines
    function step(by: int) {
        if (current + by >= 0 && current + by < tasks.length)
            chosen(current + by)
    }
    activeFocusOnTab: true
    Accessible.role: Accessible.List
    Accessible.name: "Office"
    Keys.onLeftPressed: step(-1)
    Keys.onRightPressed: step(1)
    Keys.onUpPressed: step(-columns)
    Keys.onDownPressed: step(columns)
    Theme { id: theme }
    Rectangle { anchors.fill: parent; radius: 26; color: theme.floor }
    Grid {
        id: marks
        readonly property int across: Math.max(0, Math.floor((room.width - 40) / 28))
        readonly property int down: Math.max(0, Math.floor((room.height - 32) / 28))
        anchors.centerIn: parent
        columns: across
        spacing: 26
        Repeater {
            model: marks.across * marks.down
            Rectangle { width: 2; height: 2; radius: 1; color: "#c9d1dc" }
        }
    }
    Repeater {
        model: room.tasks
        Rectangle {
            id: seat
            required property int index
            required property var modelData
            readonly property bool current: room.current === index
            objectName: "seat" + index
            x: 12 + (index % room.columns) * room.cellWidth + 3
            y: 10 + Math.floor(index / room.columns) * room.cellHeight + 3
            width: room.cellWidth - 6
            height: room.cellHeight - 6
            radius: 18
            color: current ? "#b3ffffff" : hot.hovered ? "#59ffffff" : "transparent"
            border.width: current && room.activeFocus ? 2 : 1
            border.color: current ? (room.activeFocus ? theme.focus : "#c9d1dc") : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.summary
            Accessible.selected: current
            Desk {
                anchors.horizontalCenter: parent.horizontalCenter
                y: label.y - height - 6
                height: Math.min(124, label.y - 14, seat.width * 0.72)
                tone: seat.modelData.tone
                shell: seat.modelData.accent
            }
            Column {
                id: label
                objectName: "label"
                x: 2
                width: parent.width - 4
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 7
                spacing: 1
                Copy { width: parent.width; text: seat.modelData.job; font.weight: Font.Medium; elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter }
                Copy {
                    objectName: "status"
                    width: parent.width
                    text: seat.modelData.status
                    font.pixelSize: 13
                    font.weight: seat.modelData.tone === 0 || seat.modelData.tone === 3 ? Font.Medium : Font.Normal
                    color: seat.modelData.tone === 0 ? theme.attention : seat.modelData.tone === 3 ? theme.danger : theme.quiet
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignHCenter
                }
            }
            HoverHandler { id: hot; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: { room.chosen(seat.index); room.forceActiveFocus() } }
        }
    }
}
