import QtQuick
import QtQuick.Controls.Basic

Button {
    id: pill
    property bool primary: false
    Theme { id: theme }
    height: 40
    leftPadding: 20
    rightPadding: 20
    opacity: enabled ? 1 : 0.4
    Keys.onReturnPressed: clicked()
    background: Rectangle {
        radius: height / 2
        color: pill.primary ? (pill.hovered ? theme.quiet : theme.ink) : (pill.hovered ? theme.panel : "transparent")
        border.color: pill.primary ? "transparent" : "#b4b8bf"
        Rectangle {
            visible: pill.visualFocus
            anchors.fill: parent
            anchors.margins: -4
            radius: height / 2
            color: "transparent"
            border.color: theme.focusRing
            border.width: 2
        }
    }
    contentItem: Copy {
        text: pill.text
        font.weight: Font.Medium
        color: pill.primary ? theme.panel : theme.ink
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
