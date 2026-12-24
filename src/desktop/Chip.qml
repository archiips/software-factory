import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: chip
    property int count: -1
    property bool marked: false
    property bool toggles: true
    property bool filled: false
    width: Math.min(implicitWidth, 240)
    height: 34
    leftPadding: 14
    rightPadding: 14
    activeFocusOnTab: true
    Accessible.role: toggles ? Accessible.CheckBox : Accessible.Button
    Accessible.name: text + (count >= 0 ? ", " + count : "") + (marked ? ", unsaved changes" : "")
    Accessible.checkable: toggles
    Accessible.checked: checked
    Keys.onReturnPressed: clicked()
    Theme { id: theme }
    background: Rectangle {
        radius: 17
        color: chip.checked ? theme.ink : chip.hovered ? theme.floor : chip.filled ? theme.panel : "transparent"
        border.width: chip.visualFocus ? 2 : 1
        border.color: chip.visualFocus ? theme.focusRing : chip.checked ? theme.ink : theme.line
        Rectangle { visible: chip.marked; anchors.right: parent.right; anchors.rightMargin: 2; y: -1; width: 11; height: 11; radius: 5.5; color: theme.shells[0]; border.width: 2; border.color: theme.page }
    }
    contentItem: Copy {
        text: chip.text + (chip.count >= 0 ? "  " + chip.count : "")
        font.pixelSize: 13
        font.weight: Font.Medium
        color: chip.checked ? theme.panel : theme.ink
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideMiddle
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
