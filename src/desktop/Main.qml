pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Window {
    id: shell
    required property var controller
    required property var panel
    required property bool showLive
    width: 1040
    height: 660
    minimumWidth: 920
    minimumHeight: 600
    visible: true
    title: "Software Factory"
    Theme { id: theme }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#e9edf2" }
            GradientStop { position: 0.5; color: "#f4f6f9" }
            GradientStop { position: 1; color: "#fbfbfa" }
        }
    }
    Bot { x: 40; y: 20; height: 26; shell: theme.shells[5] }
    Copy { x: 78; y: 24; text: "Software Factory"; font.pixelSize: 16; font.weight: Font.DemiBold; font.letterSpacing: -0.3 }
    Copy { anchors.right: parent.right; anchors.rightMargin: 40; y: 25; text: shell.showLive ? "Live agents" : "Sample data"; color: theme.quiet }
    Board {
        visible: !shell.showLive
        anchors.fill: parent
        sessions: shell.controller.sessions
        busy: shell.controller.busy
        notice: shell.controller.notice
        onRequested: shell.controller.replaySample()
    }
    Live {
        visible: shell.showLive
        anchors.fill: parent
        panel: shell.panel
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 22
        width: tabs.width + 8
        height: 48
        radius: 24
        color: theme.panel
        border.color: theme.line
        Row {
            id: tabs
            anchors.centerIn: parent
            Repeater {
                model: ["Sessions", "Live checks"]
                Button {
                    id: tab
                    required property int index
                    required property string modelData
                    readonly property bool current: shell.showLive === (index === 1)
                    objectName: "tab" + index
                    enabled: !shell.panel.busy || current
                    opacity: enabled ? 1 : 0.4
                    height: 40
                    leftPadding: 20
                    rightPadding: 20
                    text: modelData
                    Accessible.role: Accessible.PageTab
                    Accessible.selected: current
                    Keys.onReturnPressed: clicked()
                    onClicked: shell.showLive = index === 1
                    background: Rectangle {
                        radius: 20
                        color: tab.current ? theme.ink : tab.hovered ? "#eef1f5" : "transparent"
                        border.color: tab.visualFocus ? theme.focus : "transparent"
                        border.width: 2
                    }
                    contentItem: Copy { text: tab.text; font.weight: Font.Medium; color: tab.current ? "#ffffff" : theme.ink; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }
    }
}
