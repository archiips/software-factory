pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property var jobs
    readonly property var inbox: jobs.state.inbox ?? ({})
    readonly property var needs: inbox.needs ?? []
    readonly property var moving: inbox.moving ?? []
    readonly property string here: jobs.state.project?.id ?? ""
    readonly property bool fresh: !!jobs.state.projects && !jobs.state.projects.some(place => place.real) && needs.length === 0 && moving.length === 0 && landed.length === 0
    readonly property bool wide: width > 1000
    readonly property var landed: inbox.landed ?? []
    function ago(when: real): string {
        const minutes = Math.max(0, Math.round((Date.now() - when) / 60000))
        return minutes < 1 ? "just now" : minutes < 60 ? many(minutes, "minute") + " ago" : minutes < 1440 ? many(Math.floor(minutes / 60), "hour") + " ago" : minutes < 2880 ? "yesterday" : Math.floor(minutes / 1440) + " days ago"
    }
    signal looked(string project, int job)
    signal weighed(string project, int job)
    signal planned(string project)
    signal added
    signal enrolled
    function many(count: int, word: string): string {
        return count + " " + word + (count === 1 ? "" : "s")
    }
    function why(need: var): string {
        return speech.why(need)
    }
    function pose(need: var): int {
        return need.kind === "job" && ["strayed", "broken", "ruleless", "lost", "failed"].includes(need.standing) ? 3 : need.safe || need.kind === "ready" || need.kind === "combined" ? 2 : 0
    }
    function look(need: var): void {
        if (need.kind === "plan")
            planned(need.project)
        else if (need.kind === "pull" || need.kind === "job" && ["broken", "asking", "unchecked"].includes(need.standing))
            weighed(need.project, need.job)
        else
            looked(need.project, need.job ?? 0)
    }
    function merge(need: var): void {
        if (need.project !== here)
            jobs.choose(need.project)
        jobs.merge(need.link)
    }
    onVisibleChanged: if (visible) jobs.look()
    Component.onCompleted: if (visible) jobs.look()
    Theme { id: theme }
    Words { id: speech }
    component Line: Rectangle { width: parent.width; height: 1; color: theme.line }
    Column {
        objectName: "fresh"
        visible: page.fresh
        anchors.centerIn: parent
        width: Math.min(560, parent.width - 80)
        spacing: 14
        Image { anchors.horizontalCenter: parent.horizontalCenter; width: 140; height: 140; mipmap: true; source: "art/studio/2.png" }
        Copy { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; title: true; font.pixelSize: 28; text: "What should the bots work on?" }
        Copy { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: theme.quiet; text: "Add a folder with your project in it. Nothing changes until you say so." }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8
            Pill { objectName: "enroll"; primary: true; text: "Add a project"; onClicked: page.enrolled() }
            Pill { objectName: "practice"; text: "Try practice jobs"; onClicked: page.looked(page.here, 0) }
        }
    }
    Scroller {
        id: scroll
        visible: !page.fresh
        anchors.fill: parent
        contentHeight: all.height + 80
        Column {
            id: all
            x: 40
            y: 48
            width: Math.min(1080, scroll.width - 80)
            spacing: 10
            Item {
                width: parent.width
                height: 66
                Copy { objectName: "headline"; hero: true; text: !page.jobs.state.inbox ? "" : page.needs.length === 0 ? "Nothing needs you." : page.needs.length === 1 ? "1 thing needs you." : page.needs.length + " things need you."; Accessible.role: Accessible.Heading }
                Pill { objectName: "addWork"; anchors.right: parent.right; y: 6; text: "Add work"; onClicked: page.added() }
            }
            Repeater {
                model: page.needs.length
                Rectangle {
                    id: card
                    required property int index
                    readonly property var need: page.needs[index] ?? ({})
                    readonly property bool quick: need.kind === "pull" && need.safe === true
                    objectName: "need" + index
                    width: all.width
                    height: Math.max(92, words.height + 28)
                    radius: 18
                    color: theme.panel
                    border.color: theme.line
                    Image { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 64; height: 64; mipmap: true; source: "art/studio/" + page.pose(card.need) + ".png" }
                    Column {
                        id: words
                        x: 92
                        anchors.verticalCenter: parent.verticalCenter
                        width: (route.visible ? route.x : actions.x) - x - 20
                        spacing: 3
                        Copy { width: parent.width; elide: Text.ElideRight; font.pixelSize: 16; font.weight: Font.Medium; text: card.need.title ?? "" }
                        Copy { width: parent.width; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: (card.need.place ?? "") + (card.need.kind === "plan" ? ", from Chief" : "") }
                        Copy { objectName: "why" + card.index; width: parent.width; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: page.why(card.need) }
                    }
                    Route { id: route; visible: page.wide && card.need.stage !== undefined; x: parent.width - 220 - width; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: 2; at: card.need.stage ?? 0; waiting: true }
                    Row {
                        id: actions
                        anchors.right: parent.right
                        anchors.rightMargin: 18
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 8
                        Pill { objectName: "look" + card.index; primary: !card.quick; text: "Look"; Accessible.name: "Look at " + (card.need.title ?? ""); onClicked: page.look(card.need) }
                        Pill { objectName: "merge" + card.index; visible: card.quick; primary: true; enabled: !page.jobs.busy && (page.inbox.free === true || card.need.project === page.here); text: "Merge it"; Accessible.name: "Merge " + (card.need.title ?? ""); onClicked: page.merge(card.need) }
                    }
                }
            }
            Copy { objectName: "trouble"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: theme.attention; text: page.jobs.state.trouble ?? "" }
            Copy { visible: page.moving.length > 0; topPadding: 22; bottomPadding: 6; title: true; text: "Still moving" }
            Repeater {
                model: page.moving.length
                Item {
                    id: row
                    required property int index
                    readonly property var job: page.moving[index] ?? ({})
                    objectName: "moving" + index
                    width: all.width
                    height: 62
                    Copy { width: path.x - 20; elide: Text.ElideRight; font.weight: Font.Medium; text: row.job.title ?? "" }
                    Copy { y: 22; width: path.x - 20; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: (row.job.place ?? "") + ", " + speech.doing(row.job) }
                    Route { id: path; anchors.right: parent.right; y: 2; at: row.job.stage ?? 0 }
                    Line { anchors.bottom: parent.bottom }
                }
            }
            Copy { visible: page.landed.length > 0; topPadding: 22; bottomPadding: 6; title: true; text: "Merged lately" }
            Repeater {
                model: page.landed.length
                Item {
                    id: past
                    required property int index
                    readonly property var job: page.landed[index] ?? ({})
                    objectName: "landed" + index
                    width: all.width
                    height: 62
                    Copy { width: view.x - 20; elide: Text.ElideRight; font.weight: Font.Medium; text: past.job.title ?? "" }
                    Copy { y: 22; width: view.x - 20; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: (past.job.place ?? "") + ", merged by " + (past.job.alone ? "the app" : "you") + ", " + page.ago(past.job.when ?? 0) }
                    Link { id: view; objectName: "view" + past.index; anchors.right: parent.right; y: 8; text: "Look"; Accessible.name: "Look at " + (past.job.title ?? ""); onClicked: page.weighed(past.job.project, past.job.job) }
                    Line { anchors.bottom: parent.bottom }
                }
            }
        }
    }
}
