pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Window {
    id: shell
    required property var controller
    required property var panel
    property bool greet: false
    property bool still: false
    required property var jobs
    required property var rules
    property bool use3D: false
    required property string view
    property bool returning: false
    property bool darkMode: Qt.application.arguments.includes("--dark")
    width: Math.max(984, Math.min(1440, Screen.desktopAvailableWidth - 64))
    height: Math.max(600, Math.min(820, Screen.desktopAvailableHeight - 82))
    minimumWidth: 984
    minimumHeight: 600
    visible: true
    title: "Software Factory"
    onSceneGraphError: Qt.exit(7)
    function visit(view: string): void {
        returning = false
        shell.view = view
    }
    function openJob(project: string, job: int): void {
        practice.pick(project)
        practice.chosen = job
        visit("jobs")
    }
    function openLook(project: string, job: int): void {
        practice.pick(project)
        weighing.open(job)
        visit("look")
    }
    onActiveChanged: if (active && view === "look") weighing.returned()
    function openPlan(project: string): void {
        openJob(project, 0)
        practice.adding = true
    }
    function enroll(): void {
        policies.enroll()
        shell.view = "rules"
        returning = true
    }
    readonly property bool lived: (jobs.state.projects ?? []).some(place => place.real) || side.bots.length > 0
    Staff { id: staff; bots: side.bots }
    Theme { id: theme }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: theme.dark ? "#20212a" : "#fdfcfb" }
            GradientStop { position: 0.5; color: theme.dark ? "#1c1d25" : "#faf9f7" }
            GradientStop { position: 1; color: theme.dark ? "#14151b" : "#f3f2f0" }
        }
    }
    Side {
        id: side
        objectName: "side"
        height: parent.height
        folded: shell.width < 1148
        jobs: shell.jobs
        view: shell.view
        locked: shell.panel.busy
        onWent: view => shell.visit(view)
        onOpened: (project, job) => shell.openJob(project, job)
        onPlanned: project => shell.openPlan(project)
        onEnrolled: shell.enroll()
    }
    Item {
        id: stage
        anchors.left: side.right
        anchors.right: parent.right
        height: parent.height
        Needs {
            id: needed
            objectName: "needs"
            visible: shell.view === "needs"
            focus: visible
            anchors.fill: parent
            jobs: shell.jobs
            onLooked: (project, job) => shell.openJob(project, job)
            onWeighed: (project, job) => shell.openLook(project, job)
            onPlanned: project => shell.openPlan(project)
            onAdded: {
                shell.visit("jobs")
                practice.go("add")
            }
            onEnrolled: shell.enroll()
        }
        Look {
            id: weighing
            objectName: "look"
            visible: shell.view === "look"
            focus: visible
            anchors.fill: parent
            jobs: shell.jobs
            onClosed: shell.visit("needs")
            onDetailed: job => {
                practice.chosen = job
                shell.visit("jobs")
            }
        }
        Board {
            id: board
            objectName: "board"
            staff: shell.lived && !timeline ? staff.members : null
            onOpened: bot => bot.plan ? shell.openPlan(bot.place) : bot.weigh ? shell.openLook(bot.place, bot.work) : shell.openJob(bot.place, bot.work)
            onHired: {
                shell.visit("jobs")
                practice.go("add")
            }
            visible: ["list", "office", "timeline"].includes(shell.view)
            focus: visible
            use3D: shell.use3D
            motion: !shell.still
            hushed: tour.shown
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
            jobs: shell.jobs
            running: board.tasks.reduce((all, task) => { if (task.tone < 2) all[task.project] = (all[task.project] ?? 0) + 1; return all }, {})
        }
        Connections {
            target: shell.rules
            function onActivated() {
                if (!shell.returning)
                    return
                shell.returning = false
                shell.jobs.choose(shell.rules.state.project)
                shell.view = "jobs"
            }
        }
        Jobs {
            id: practice
            objectName: "practice"
            beside: true
            visible: shell.view === "jobs"
            focus: visible
            anchors.fill: parent
            jobs: shell.jobs
            onRulesWanted: project => {
                if (project)
                    shell.rules.select(project)
                else
                    policies.enroll()
                shell.view = "rules"
                shell.returning = true
            }
        }
        Copy { anchors.right: parent.right; anchors.rightMargin: shell.view !== "office" ? 104 : shell.use3D ? 262 : 186; y: 25; text: shell.view === "live" ? "Live agents" : ["needs", "look", "rules", "jobs"].includes(shell.view) ? "" : "Sample data"; color: theme.quiet }
        Glyph {
            objectName: "help"
            anchors.right: parent.right
            anchors.rightMargin: 58
            y: 14
            enabled: !shell.panel.busy
            text: "Show me around"
            drawing: "M10 2.5a7.5 7.5 0 1 0 0 15a7.5 7.5 0 1 0 0-15z M7.8 8a2.2 2.2 0 1 1 3.3 1.9c-.8.5-1.1.9-1.1 1.7 M10 14.2v.1"
            onClicked: tour.start()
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
            objectName: "looks"
            visible: side.board
            width: tabs.width + 8
            height: 48
            radius: 24
            color: theme.panel
            border.color: theme.line
            Row {
                id: tabs
                anchors.centerIn: parent
                Repeater {
                    id: places
                    model: [["Office", "office"], ["List", "list"]].concat(shell.lived ? [] : [["Timeline", "timeline"]])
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
                        onClicked: shell.visit(modelData[1])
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
    Tour {
        id: tour
        objectName: "tour"
        motion: !shell.still
        anchors.fill: parent
        steps: [
            { title: "Welcome to your office.", body: "Every bot is an agent working on a task. Want a quick look around? It takes under a minute.", view: "office", pose: 0, go: "Show me around" },
            { title: "Hand up? It needs you.", body: "Orange bots are waiting for an answer. This card says what they're doing and where to answer. Press N to jump to the next one.", view: "office", pose: 0, seek: true, marks: () => [board.brief] },
            { title: shell.lived ? "Prefer a list?" : "Two more ways to look.", body: shell.lived ? "List shows the same bots, with whoever needs you at the top." : "List puts whoever needs you at the top. Timeline shows what happened, in order.", view: "list", pose: 1, marks: () => [places.itemAt(1), places.itemAt(places.count - 1)] },
            { title: "Put bots to work.", body: "Pick a project here, press Add work and say what you want done. Another bot checks the work, and you decide what to keep.", view: "jobs", pose: 5, marks: () => [side.mark("jobs")] },
            { title: "You set the rules.", body: "Rules decides what a bot has to prove before its work counts as done.", view: "rules", pose: 4, marks: () => [side.mark("rules")] },
            { title: "That's the tour.", body: shell.lived ? "Click any bot to see its job. The ? up top brings this back." : "The office is showing sample bots until you add a project, so click anything you like. The ? up top brings this back.", view: "office", pose: 2, go: "Try practice jobs" }
        ]
        onEntered: step => {
            shell.view = step.view
            if (step.seek && board.selected?.tone !== 0)
                board.seek()
        }
        onFinished: choice => {
            shell.controller.finishTour()
            if (choice)
                shell.view = choice
            const page = shell.view === "jobs" ? practice : shell.view === "rules" ? policies : shell.view === "needs" ? needed : shell.view === "look" ? weighing : board
            page.forceActiveFocus()
        }
        Component.onCompleted: if (shell.greet) start()
    }
}
