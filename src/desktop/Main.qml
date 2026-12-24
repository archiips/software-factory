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
    Board {
        id: offline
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
    Button {
        id: switcher
        objectName: "switcher"
        enabled: !shell.panel.busy
        x: 248
        y: 16
        width: 160
        height: 36
        text: shell.showLive ? "←  Offline replay" : "Live checks  →"
        onClicked: shell.showLive = !shell.showLive
        background: Rectangle { radius: 9; color: switcher.hovered ? "#3a586b" : "#2c4056"; border.color: switcher.visualFocus ? "#78e1c5" : "transparent" }
        contentItem: Text { text: switcher.text; color: "#ffffff"; font.pixelSize: 14; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
    }
}
