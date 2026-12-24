import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: field
    Theme { id: theme }
    height: 36
    leftPadding: 14
    rightPadding: 14
    placeholderTextColor: theme.quiet
    color: theme.ink
    selectionColor: theme.focusRing
    selectedTextColor: theme.panel
    font.family: "Mali"
    font.pixelSize: 14
    activeFocusOnTab: true
    Accessible.name: placeholderText
    background: Rectangle {
        radius: 12
        color: theme.page
        border.width: field.activeFocus ? 2 : 1
        border.color: field.activeFocus ? theme.focusRing : theme.line
    }
}
