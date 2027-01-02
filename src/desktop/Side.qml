pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

FocusScope {
    id: side
    required property var jobs
    required property string view
    property bool locked: false
    property bool folded: false
    property bool every: false
    readonly property var places: jobs.state.projects ?? []
    readonly property var shown: every || places.length <= 6 ? places : places.slice(0, 5)
    readonly property var inbox: jobs.state.inbox ?? ({})
    readonly property int count: (inbox.needs ?? []).length
    readonly property bool board: ["office", "list", "timeline"].includes(view)
    readonly property var bots: {
        const all = []
        for (const need of inbox.needs ?? [])
            if (["job", "pull", "plan"].includes(need.kind))
                all.push({ key: need.kind === "plan" ? "plan-" + need.project : "job-" + need.job, role: need.kind === "plan" ? "Chief" : "Builder", title: need.title, tone: ["strayed", "broken", "ruleless", "lost", "failed"].includes(need.standing) ? 3 : 0, doing: "needs you", reason: speech.why(need), project: need.project, place: need.place ?? "", job: need.job ?? 0, plan: need.kind === "plan", weigh: need.kind === "pull" || ["broken", "asking", "unchecked"].includes(need.standing) })
        for (const job of inbox.moving ?? [])
            if (job.standing === "working" || job.standing === "checking") {
                const doing = speech.doing(job)
                all.push({ key: "job-" + job.job, role: job.standing === "working" ? "Builder" : job.stage === 1 ? "Tester" : "Reviewer", title: job.title, tone: 1, doing: "working", reason: doing[0].toUpperCase() + doing.slice(1) + ".", project: job.project, place: job.place ?? "", job: job.job, plan: false, weigh: false })
            }
        return all
    }
    readonly property var working: bots.filter(bot => bot.doing === "working")
    signal went(string view)
    signal opened(string project, int job)
    signal planned(string project)
    signal enrolled
    function load(project: string): int {
        return (inbox.needs ?? []).concat(inbox.moving ?? []).filter(one => one.project === project).length
    }
    function mark(name: string): Item {
        return name === "rules" ? rules : sites.count > 0 ? sites.itemAt(0) : enroll
    }
    width: folded ? 64 : 228
    Theme { id: theme }
    Words { id: speech }
    component Face: Rectangle {
        id: face
        property int tone: 0
        height: width
        radius: width / 2
        color: Qt.alpha(theme.shells[tone], theme.dark ? 0.3 : 0.24)
        Image { anchors.fill: parent; mipmap: true; source: "art/studio/face" + face.tone + ".png" }
    }
    component Entry: AbstractButton {
        id: entry
        property string drawing: ""
        property string letter: ""
        property int tone: -1
        property string aside: ""
        property string under: ""
        property bool on: false
        property bool loud: false
        width: parent.width
        height: under && !side.folded ? 48 : 34
        enabled: !side.locked || on
        opacity: enabled ? 1 : 0.4
        activeFocusOnTab: true
        Accessible.name: text + (under ? ", " + under : "") + (aside ? ", " + aside : "")
        ToolTip.text: Accessible.name
        ToolTip.visible: hovered && side.folded
        ToolTip.delay: 400
        Keys.onReturnPressed: clicked()
        background: Rectangle {
            radius: 11
            color: entry.on ? theme.picked : entry.hovered ? Qt.alpha(theme.picked, 0.5) : "transparent"
            border.width: 2
            border.color: entry.visualFocus ? theme.focusRing : "transparent"
        }
        contentItem: Item {
            Face { visible: entry.tone >= 0; x: 4; anchors.verticalCenter: parent.verticalCenter; width: 32; tone: Math.max(0, entry.tone) }
            Shape {
                visible: entry.drawing !== ""
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                width: 20
                height: 20
                preferredRendererType: Shape.CurveRenderer
                ShapePath { strokeColor: theme.ink; fillColor: "transparent"; strokeWidth: 1.6; capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin; PathSvg { path: entry.drawing } }
            }
            Rectangle { visible: entry.letter !== ""; x: 9; anchors.verticalCenter: parent.verticalCenter; width: 22; height: 22; radius: 7; color: theme.panel; border.color: theme.line; Copy { anchors.centerIn: parent; font.pixelSize: 12; font.weight: Font.Medium; text: entry.letter } }
            Copy { visible: !side.folded; x: 42; width: (entry.loud ? badge.x : more.x) - x - 6; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: entry.under ? -9 : 0; elide: Text.ElideRight; font.weight: entry.on ? Font.Medium : Font.Normal; text: entry.text }
            Copy { visible: !side.folded && entry.under !== ""; x: 42; width: parent.width - x - 10; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: 9; elide: Text.ElideRight; font.pixelSize: 12; color: entry.tone === 0 ? theme.attention : theme.quiet; text: entry.under }
            Copy { id: more; visible: !side.folded && !entry.loud; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 12; color: theme.quiet; text: entry.aside }
            Rectangle { id: badge; visible: entry.loud && !side.folded; anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter; width: Math.max(24, number.implicitWidth + 12); height: 20; radius: 10; color: theme.attentionTint; Copy { id: number; anchors.centerIn: parent; font.pixelSize: 12; font.weight: Font.Medium; color: theme.attention; text: entry.aside } }
            Rectangle { visible: entry.loud && side.folded; x: 25; y: 4; width: 10; height: 10; radius: 5; color: "#f0a13a" }
        }
    }
    component Label: Copy { leftPadding: 12; topPadding: 14; bottomPadding: 4; font.pixelSize: 12; color: theme.quiet }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: theme.dark ? "#1f232b" : "#e9f1f4" }
            GradientStop { position: 0.55; color: theme.dark ? "#211f2a" : "#f3edf4" }
            GradientStop { position: 1; color: theme.dark ? "#1b1b25" : "#eceaf6" }
        }
        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: theme.line }
    }
    Face { x: side.folded ? 13 : 14; y: 14; width: 38; tone: 5 }
    Copy { visible: !side.folded; x: 60; y: 24; title: true; font.pixelSize: 17; text: "Software Factory" }
    Scroller {
        y: 66
        width: parent.width
        height: foot.y - y - 8
        contentHeight: main.height
        Column {
            id: main
            x: 12
            width: side.width - 24
            Entry { objectName: "goNeeds"; text: "Needs you"; aside: side.count > 0 ? side.count : ""; loud: side.count > 0; on: side.view === "needs" || side.view === "look"; drawing: "M3 11l2-7h10l2 7v4a1.5 1.5 0 0 1-1.5 1.5h-11a1.5 1.5 0 0 1-1.5-1.5z M3 11h4l1.2 2h3.6l1.2-2h4"; onClicked: side.went("needs") }
            Entry { objectName: "goOffice"; text: "Office"; on: side.board; drawing: "M2.5 8h15 M5 8v8 M15 8v8 M7 3h6v5h-6z"; onClicked: side.went("office") }
            Label { visible: !side.folded; text: "Projects" }
            Item { visible: side.folded; width: 1; height: 14 }
            Repeater {
                id: sites
                model: side.shown
                Entry {
                    required property var modelData
                    readonly property int count: side.load(modelData.id)
                    objectName: "site-" + modelData.id
                    text: modelData.name
                    letter: modelData.name.slice(0, 1).toUpperCase()
                    aside: count ? count + (count === 1 ? " job" : " jobs") : ""
                    on: side.view === "jobs" && side.jobs.state.project?.id === modelData.id
                    onClicked: side.opened(modelData.id, 0)
                }
            }
            Entry { objectName: "every"; visible: side.places.length > side.shown.length; opacity: 0.7; text: "Show " + (side.places.length - side.shown.length) + " more"; drawing: "M5 8l5 5l5-5"; onClicked: side.every = true }
            Entry { id: enroll; objectName: "goEnroll"; text: "Add a project"; drawing: "M10 4v12 M4 10h12"; onClicked: side.enrolled() }
            Label { visible: !side.folded && side.working.length > 0; text: "Bots at work" }
            Item { visible: side.folded; width: 1; height: 14 }
            Repeater {
                model: side.working.slice(0, 7)
                Entry {
                    required property var modelData
                    required property int index
                    objectName: "bot" + index
                    text: modelData.title
                    under: modelData.role + ", " + modelData.doing
                    tone: modelData.tone
                    onClicked: modelData.plan ? side.planned(modelData.project) : side.opened(modelData.project, modelData.job)
                }
            }
            Copy { visible: !side.folded && side.working.length > 7; leftPadding: 42; topPadding: 6; font.pixelSize: 12; color: theme.quiet; text: (side.working.length - 7) + " more working" }
        }
    }
    Column {
        id: foot
        x: 12
        width: side.width - 24
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 14
        Entry { id: rules; objectName: "goRules"; text: "Rules"; on: side.view === "rules"; drawing: "M5 2.5h10v15h-10z M8 7h4 M8 10h4 M8 13h2"; onClicked: side.went("rules") }
        Entry { objectName: "goLive"; text: "Live checks"; on: side.view === "live"; drawing: "M2.5 10h3l2.5-6l4 12l2.5-6h3"; onClicked: side.went("live") }
    }
}
