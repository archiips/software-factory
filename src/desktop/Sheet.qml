import QtQuick

Rectangle {
    id: veil
    property alias source: content.sourceComponent
    property bool shown: false
    signal dismissed
    visible: shown
    color: theme.veil
    Theme { id: theme }
    MouseArea { anchors.fill: parent; hoverEnabled: true; onWheel: wheel => wheel.accepted = true; onClicked: veil.dismissed() }
    Keys.onEscapePressed: dismissed()
    Rectangle {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -10
        width: Math.min(560, parent.width - 80)
        height: Math.min(parent.height - 60, (content.item as Item)?.implicitHeight + 56)
        radius: 26
        color: theme.panel
        border.color: theme.line
        MouseArea { anchors.fill: parent }
        Loader {
            id: content
            x: 28
            y: 28
            width: parent.width - 56
            height: parent.height - 56
            active: veil.shown
            focus: veil.shown
            onLoaded: (item as Item).forceActiveFocus()
        }
    }
}
