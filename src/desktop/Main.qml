pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Window {
    id: shell
    required property var controller
    required property var panel
    required property var arena
    required property var jobs
    required property var rules
    property bool use3D: false
    required property string view
    property bool darkMode: Qt.application.arguments.includes("--dark")
    width: Math.max(920, Math.min(1280, Screen.desktopAvailableWidth - 64))
    height: Math.max(600, Math.min(820, Screen.desktopAvailableHeight - 82))
    minimumWidth: 920
    minimumHeight: 600
    visible: true
    title: "Software Factory"
    Theme { id: theme }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: theme.dark ? "#20212a" : "#fdfcfb" }
            GradientStop { position: 0.5; color: theme.dark ? "#1c1d25" : "#faf9f7" }
            GradientStop { position: 1; color: theme.dark ? "#14151b" : "#f3f2f0" }
        }
    }
    Board {
        id: board
        visible: ["list", "office", "timeline"].includes(shell.view)
        focus: visible
        use3D: shell.use3D
        verdicts: shell.controller.verdicts
        seats: shell.controller.seats
        onSeated: seats => shell.controller.keepSeats(seats)
        onVisited: (project, rule) => {
            shell.rules.select(project)
            policies.current = rule
            shell.view = "rules"
        }
        office: shell.view === "office"
        timeline: shell.view === "timeline"
        events: shell.controller.events
        anchors.fill: parent
        sessions: shell.controller.sessions
        busy: shell.controller.busy
        notice: shell.controller.notice
        onRequested: shell.controller.replaySample()
    }
    Live {
        visible: shell.view === "live"
        anchors.fill: parent
        panel: shell.panel
    }
    Policies {
        id: policies
        objectName: "policies"
        visible: shell.view === "rules"
        focus: visible
        anchors.fill: parent
        rules: shell.rules
        running: board.tasks.reduce((all, task) => { if (task.tone < 2) all[task.project] = (all[task.project] ?? 0) + 1; return all }, {})
    }
    Jobs {
        objectName: "practice"
        visible: shell.view === "jobs"
        focus: visible
        anchors.fill: parent
        jobs: shell.jobs
    }
    Loader {
        id: contest
        anchors.fill: parent
        active: shell.view === "contest"
        focus: active
        sourceComponent: Contest {
            objectName: "contest"
            focus: true
            arena: shell.arena
            use3D: shell.use3D
            onClosed: shell.view = shell.arena.home || "list"
        }
    }
    Image { x: shell.view === "office" ? 22 : 38; y: 16; width: 34; height: 34; mipmap: true; source: "art/studio/5.png"; sourceClipRect: Qt.rect(232, 42, 396, 396) }
    Copy { x: shell.view === "office" ? 62 : 78; y: 24; title: true; text: "Software Factory"; font.pixelSize: 17 }
    Copy { anchors.right: parent.right; anchors.rightMargin: shell.view !== "office" ? 66 : shell.use3D ? 224 : 148; y: 25; text: shell.view === "live" ? "Live agents" : ["contest", "rules", "jobs"].includes(shell.view) ? "" : "Sample data"; color: theme.quiet }
    Pill {
        objectName: "compare"
        visible: shell.view === "list" || shell.view === "timeline"
        anchors.right: parent.right
        anchors.rightMargin: 172
        y: 17
        height: 32
        leftPadding: 14
        rightPadding: 14
        enabled: !shell.panel.busy
        text: "Compare views"
        onClicked: shell.view = "contest"
    }
    Glyph {
        objectName: "appearance"
        anchors.right: parent.right
        anchors.rightMargin: 20
        y: 14
        text: shell.darkMode ? "Light mode" : "Dark mode"
        drawing: shell.darkMode ? "M10 6.5a3.5 3.5 0 1 0 0 7a3.5 3.5 0 1 0 0-7z M10 1.8v1.4 M10 16.8v1.4 M1.8 10h1.4 M16.8 10h1.4 M4.2 4.2l1 1 M14.8 14.8l1 1 M4.2 15.8l1-1 M14.8 5.2l1-1" : "M16.5 11.8A7 7 0 1 1 8.2 3.5a5.6 5.6 0 0 0 8.3 8.3z"
        onClicked: shell.darkMode = !shell.darkMode
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 22
        visible: shell.view !== "contest"
        width: tabs.width + 8
        height: 48
        radius: 24
        color: theme.panel
        border.color: theme.line
        Row {
            id: tabs
            anchors.centerIn: parent
            Repeater {
                model: [["List", "list"], ["Office", "office"], ["Timeline", "timeline"], ["Jobs", "jobs"], ["Rules", "rules"], ["Live checks", "live"]]
                Button {
                    id: tab
                    required property int index
                    required property var modelData
                    readonly property bool current: shell.view === modelData[1]
                    objectName: "tab" + index
                    enabled: !shell.panel.busy || current
                    opacity: enabled ? 1 : 0.4
                    height: 40
                    leftPadding: 20
                    rightPadding: 20
                    text: modelData[0]
                    Accessible.role: Accessible.PageTab
                    Accessible.selected: current
                    Keys.onReturnPressed: clicked()
                    onClicked: shell.view = modelData[1]
                    background: Rectangle {
                        radius: 20
                        color: tab.current ? theme.ink : tab.hovered ? theme.floor : "transparent"
                        border.color: tab.visualFocus ? theme.focusRing : "transparent"
                        border.width: 2
                    }
                    contentItem: Copy { text: tab.text; font.weight: Font.Medium; color: tab.current ? theme.panel : theme.ink; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }
    }
}
