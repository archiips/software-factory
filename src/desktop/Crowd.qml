pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Row {
    id: crowd
    required property int limit
    required property int most
    property bool busy: false
    signal picked(int limit)
    spacing: 6
    Theme { id: theme }
    component Step: AbstractButton {
        id: step
        anchors.verticalCenter: parent?.verticalCenter
        width: 28
        height: 28
        activeFocusOnTab: true
        opacity: enabled ? 1 : 0.35
        Keys.onReturnPressed: clicked()
        background: Rectangle { radius: 14; color: step.hovered ? theme.floor : "transparent"; border.width: step.visualFocus ? 2 : 1; border.color: step.visualFocus ? theme.focusRing : theme.line }
        contentItem: Copy { text: step.text; font.pixelSize: 16; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    Step { objectName: "fewer"; text: "\u2212"; enabled: !crowd.busy && crowd.limit > 1; Accessible.name: "Fewer bots at a time"; onClicked: crowd.picked(crowd.limit - 1) }
    Copy { objectName: "limit"; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 13; color: theme.quiet; text: crowd.limit === 1 ? "1 bot at a time" : crowd.limit + " bots at a time" }
    Step { objectName: "more"; text: "+"; enabled: !crowd.busy && crowd.limit < crowd.most; Accessible.name: "More bots at a time"; onClicked: crowd.picked(crowd.limit + 1) }
}
