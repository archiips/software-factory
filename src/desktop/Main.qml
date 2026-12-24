import QtQuick
Window {
    id: shell
    required property var controller
    width: 1040
    height: 660
    minimumWidth: 920
    minimumHeight: 600
    visible: true
    title: "Software Factory"
    Board {
        anchors.fill: parent
        sessions: shell.controller.sessions
        busy: shell.controller.busy
        notice: shell.controller.notice
        onRequested: shell.controller.replaySample()
    }
}
