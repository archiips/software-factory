import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: link
    Theme { id: theme }
    height: 26
    padding: 0
    activeFocusOnTab: true
    opacity: enabled ? 1 : 0.4
    Keys.onReturnPressed: clicked()
    background: Rectangle { radius: 6; color: "transparent"; border.width: link.visualFocus ? 2 : 0; border.color: theme.focusRing }
    contentItem: Copy { text: link.text; font.pixelSize: 13; font.underline: true; color: link.hovered ? theme.ink : theme.quiet; verticalAlignment: Text.AlignVCenter }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
