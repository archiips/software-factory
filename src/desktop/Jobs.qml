pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property var jobs
    property bool beside: false
    readonly property var state: jobs.state
    readonly property var rows: (state.jobs ?? []).map((job, order) => ({ job, order })).sort((a, b) => Number(over(a.job)) - Number(over(b.job)) || a.order - b.order).map(entry => entry.job)
    property int chosen: 0
    readonly property var job: rows.find(entry => entry.id === chosen) ?? rows[0] ?? null
    readonly property var merged: state.merged?.space ? state.merged : null
    readonly property int outside: merged ? rows.filter(entry => !over(entry) && !merged.jobs.includes(entry.id)).length : 0
    property bool adding: false
    property bool sending: false
    property bool reaching: false
    property bool trusting: false
    readonly property var links: github.links ?? []
    readonly property string link: job?.link || links[0] || ""
    readonly property var github: state.github ?? ({})
    readonly property var reversal: job?.ending === 5 ? (github.undo ?? []).find(one => one.job === job.id) ?? null : null
    readonly property bool mergeable: link !== "" && (github.safe ?? []).includes(link)
    readonly property bool sendable: github.ahead > 0 && !github.sent && !github.sending
    readonly property bool drafting: !!state.plan?.thinking
    readonly property bool planned: drafting || (state.plan?.jobs ?? []).length > 0
    readonly property var request: state.ask?.items ? state.ask : null
    readonly property bool proven: !!merged && merged.check === 0 && merged.proven !== false
    readonly property bool guidable: project.real === true && project.ruled === true && !!project.maker && state.guided === false && !rows.some(job => !over(job) && job.paths.length === 1 && job.paths[0] === ".factory")
    readonly property bool proving: !!merged && (merged.waiting === true || merged.tests?.result === 6)
    property bool asking: false
    property int wishing: 0
    readonly property bool wishful: !!job && !!job.maker && job.phase === 3 && (job.ending === 1 && !["checking", "ruleless"].includes(job.standing) || job.ending === 2)
    readonly property bool wording: (wishful || job?.unexplained === true) && wishing === job.id
    property bool recalling: false
    readonly property int learnt: (state.lessons?.all?.length ?? 0) + (state.lessons?.once?.length ?? 0) + (state.decisions?.length ?? 0)
    function send(words: string): void {
        if (!words.trim())
            return
        if (wishful)
            jobs.redo(job.id, words)
        else
            jobs.explain(job.id, words)
        wishing = 0
    }
    property bool hiring: false
    property bool hired: false
    readonly property var levels: ["Ask me", "Run checks", "Hands-off", "Full auto"]
    property bool tidying: false
    property string wanted: ""
    readonly property bool unstaffed: project.real && project.ruled && !project.maker && makers.length > 0
    readonly property var makers: state.makers ?? []
    readonly property var team: makers.filter(maker => maker.allowed)
    readonly property var trying: team.find(maker => maker.fit === "checking") ?? null
    readonly property bool acceptable: !project.real || !!merged && merged.jobs.every(id => !!rows.find(job => job.id === id)?.maker)
    readonly property var project: state.project ?? ({ name: "Practice", real: false, ruled: true })
    signal rulesWanted(string project)
    function pick(id: string): void {
        chosen = 0
        jobs.choose(id)
    }
    property bool detailed: false
    readonly property var needy: rows.filter(job => needs(job))
    readonly property bool settled: rows.length > 0 && !rows.some(job => !over(job) && job.ending !== 2)
    readonly property var statuses: ({ checking: " is checking it", strayed: "Changed files it wasn't given", done: "Done and checked", warned: "Done, with a warning", asking: "Needs your answer", ticking: "Waiting for your checklist", permit: "Waiting to run its tests", broken: "Broke a rule", untested: "Done, tests not run", unchecked: "Done, but not checked", ruleless: "Its rules are missing" })
    readonly property var reasons: ({ ruleless: "The rules it started with are gone, so nothing can prove it. Leave it out and add it again.", checking: "", done: "", warned: "See the warning below.", asking: "The reviewer isn't sure, so it's up to you.", ticking: "Go through your steps below.", permit: "The app needs your OK first.", broken: "", untested: "There's no test command, so this doesn't count as finished.", unchecked: "Something still has to be proven. Look below." })
    function over(job: var): bool {
        return job.ending === 5 || job.ending === 6
    }
    function needs(job: var): bool {
        return !over(job) && ["strayed", "asking", "ticking", "permit", "broken", "unchecked", "ruleless", "lost", "failed"].includes(job.standing)
    }
    function many(count: int, word: string): string {
        return count + " " + word + (count === 1 ? "" : "s")
    }
    function engine(job: var): string {
        const known = (state.models ?? []).find(model => model.id === job.model)
        return (known ? known.name + (team.length > 1 ? " from " + job.maker : "") : job.model || job.maker + "'s usual model") + (job.effort ? ", " + job.effort + " thinking" : "")
    }
    function spell(seconds: int): string {
        const minutes = Math.round(seconds / 60)
        return seconds < 60 ? Math.max(1, seconds) + " s" : minutes < 60 ? minutes + " min" : Math.floor(minutes / 60) + " h " + minutes % 60 + " min"
    }
    function bill(used: var): string {
        return used.map(line => line.maker + (line.what === "work" ? " worked for " : line.what === "test" ? " tested for " : " checked for ") + spell(line.seconds) + ", " + (line.tokens ? (line.unsure ? "at least " : "") + Number(line.tokens).toLocaleString(Qt.locale("en_US"), "f", 0) + " tokens" : "tokens unknown")).join("\n")
    }
    function go(step: string): void {
        wanted = step
        if (unstaffed)
            hiring = true
        else
            settle()
    }
    function settle(): void {
        if (project.picked === false && team.length > 0 || hired)
            reaching = true
        else
            proceed()
    }
    function proceed(): void {
        const step = wanted
        wanted = ""
        if (step === "add")
            adding = true
        else if (step === "start")
            jobs.start()
    }
    function seek(): void {
        const order = rows.map(job => job.id)
        const after = needy.find(job => order.indexOf(job.id) > order.indexOf(page.job.id))
        chosen = (after ?? needy[0]).id
    }
    function named(all: var): string {
        const titles = all.jobs.map(id => rows.find(job => job.id === id)?.title ?? "").filter(title => title)
        const files = all.files.filter(file => !file.startsWith(".factory/")).length
        return titles.slice(0, 3).join(", ") + (titles.length > 3 ? " and " + (titles.length - 3) + " more" : "") + ", " + many(files, "file") + " changed"
    }
    function few(files: var): string {
        return files.slice(0, 4).join(", ") + (files.length > 4 ? " and " + (files.length - 4) + " more" : "")
    }
    function pose(job: var): int {
        if (job.phase === 0)
            return 4
        if (job.phase === 1)
            return 1
        if (job.phase === 2)
            return job.why || job.ending === 3 ? 4 : 5
        if (job.ending !== 1)
            return job.ending === 6 ? 4 : job.ending === 5 || job.ending === 7 ? 2 : 3
        return job.standing === "checking" ? 1 : job.standing === "untested" ? 4 : job.ready ? 2 : ["strayed", "asking", "ticking", "permit"].includes(job.standing) ? 0 : 3
    }
    function practise(): void {
        jobs.addPractice()
        jobs.start()
    }
    function status(job: var): string {
        if (job.phase === 0)
            return job.hold === 2 ? "Waiting for \"" + job.behind + "\"" : job.hold === 1 ? "Waiting for a free bot" : "Ready to start"
        if (job.phase === 1)
            return job.stopping ? "Pausing" : job.steps.length ? job.steps[job.steps.length - 1] : "Starting"
        if (job.phase === 2)
            return job.why || job.ending === 3 ? "Paused" : "Stopped unexpectedly"
        if (job.ending === 1)
            return job.standing === "checking" && !job.reviewer ? job.tester ? "A tester is trying it" : "Trying it out" : job.standing === "broken" && job.tried?.result === 1 ? "Something doesn't work" : job.standing === "permit" && !(page.request?.items ?? []).some(item => item.use === "tests") ? "Waiting to try it out" : (job.standing === "checking" ? "A reviewer" : "") + statuses[job.standing]
        return job.ending === 7 ? "Ready for your review" : job.ending === 5 ? undone(job) ? "Undone" : "In the project" : job.ending === 6 ? "Left out" : "Couldn't finish"
    }
    function explain(job: var): string {
        if (job.phase === 0)
            return job.hold === 2 ? "Both use the same file." : job.hold === 1 ? "" : page.state.flowing ? "" : "Press Start when you're ready."
        if (job.phase === 1)
            return ""
        if (job.phase === 2)
            return (job.why ? job.why + " " : job.ending === 3 ? "" : "The agent stopped before it reported back. ") + "Its files are safe. " + (job.others?.length ? job.others[0].name + " can carry on from where it stopped." : job.welcome === false ? "Choose who works here to carry on." : "Continue, or hand it to someone else.")
        if (job.ending === 1)
            return job.standing === "strayed" ? "It also changed " + few(job.strays) + ". Allow that, or leave the job out." : job.standing === "checking" && !job.reviewer ? job.tester ? "" : "" : job.standing === "broken" && job.tried?.result === 1 ? "Send it back to be fixed, or say it's fine below." : job.standing === "broken" && !job.proof.some(rule => (rule.judged || rule.yours) && rule.result === 1) ? "Send it back to be fixed, or leave it out." : reasons[job.standing]
        return job.ending === 7 ? page.mergeable && page.link === job.link ? "Done and checked." : "Done and checked. Merge or close it on GitHub." : job.ending === 5 ? undone(job) ? "This was merged, then taken out again." : page.reversal?.note ?? "" : job.ending === 6 ? (job.copy ? "Its work is kept in its own copy, not in the project." : "Its work isn't in the project, and its copy is gone.") : "The builder stopped and says it isn't finished. If the note sounds fine, have it checked."
    }
    function undone(job: var): bool {
        return (job.story ?? []).some(entry => entry.who === "You" && entry.event === "undid it")
    }
    function note(job: var): string {
        const last = (job.story ?? []).filter(entry => entry.event.startsWith("said: ")).pop()
        return last ? told(last) : ""
    }
    function role(entry: var): string {
        return ["You", "The app", "Chief"].includes(entry.who) ? entry.who : /^(checked|could not check|read what)/.test(entry.event) ? "A reviewer" : /^(tested|tried)/.test(entry.event) ? "A tester" : "The builder"
    }
    function told(entry: var): string {
        if (entry.event.startsWith("said: "))
            return role(entry) + ": " + entry.event.slice(6)
        if (entry.event.startsWith("wants: "))
            return "You asked: " + entry.event.slice(7)
        if (entry.event.startsWith("why: "))
            return "You said: " + entry.event.slice(5)
        if (entry.event.startsWith("caught: "))
            return "Caught a mistake you corrected before: " + entry.event.slice(8)
        if (entry.event.startsWith("held: "))
            return role(entry) + " paused. " + entry.event.slice(6)
        if (entry.event.startsWith("worked with "))
            return role(entry) + " started working with " + entry.event.slice(12)
        if (entry.event.startsWith("checked with "))
            return role(entry) + " checked it with " + entry.event.slice(13)
        if (entry.event.startsWith("removed copy"))
            return "You removed its old copy"
        if (entry.event.startsWith("moved to "))
            return "This job moved to " + entry.event.slice(9)
        const words = { "created": "added this job", "worked": "started working", "stopped": "paused", "finished": "finished", "failed": "couldn't finish", "lost": "stopped unexpectedly", "interrupted": "was cut off when the app closed", "tried it like a user": "tried it like a user", "tested it": "tested it", "tried the jobs together": "tried it together with the other jobs", "excused what was tried": "said it's fine like this", "handed over": "handed it over", "took over": "is a new bot, and took over", "allowed more files": "allowed the extra files", "left out": "left it out", "suggested": "suggested this job", "checked": "checked it", "could not check": "couldn't finish checking it", "answered": "settled a check", "sent back": "sent it back", "asked again": "asked for another try", "asked for a check": "asked for a check", "accepted": "added it to the project", "merged": "merged it on GitHub", "closed": "closed the pull request", "ran the tests": "ran the tests" }
        return role(entry) + " " + (words[entry.event] ?? entry.event)
    }
    onVisibleChanged: if (visible) jobs.look()
    Component.onCompleted: if (visible) jobs.look()
    Theme { id: theme }
    Item {
        id: main
        anchors.fill: parent
        visible: !page.adding
        Copy { x: 40; y: 84; text: "Jobs."; hero: true }
        Place { id: spot; x: 40; y: 136; fixed: page.beside; project: page.project; projects: page.state.projects ?? []; about: !page.project.real ? "Pretend bots, free to try." : !page.project.maker ? "" : page.project.maker + (page.github.trusted && page.github.held ? ". Merging is stopped everywhere." : page.github.trusted ? ". Merges safe work." : ""); onPicked: id => page.pick(id); onMore: page.rulesWanted("") }
        Link { id: hire; objectName: "hire"; x: spot.x + spot.width + 10; y: 138; visible: page.project.real && page.project.ruled && page.makers.length > 0; enabled: !page.jobs.busy; text: page.project.maker ? "Change" : "Choose who works here"; Accessible.name: "Choose who works here"; onClicked: { page.wanted = ""; page.hiring = true } }
        Link { id: deliver; objectName: "reach"; x: hire.x + hire.width + 14; y: 138; visible: hire.visible && !!page.project.maker && page.project.picked !== undefined; enabled: !page.jobs.busy; text: page.project.picked ? page.levels[page.project.reach] : "Choose a mode"; Accessible.name: "How much bots do by themselves, " + text; onClicked: { page.wanted = ""; page.reaching = true } }
        Link { id: halt; objectName: "halt"; x: deliver.x + deliver.width + 14; y: 138; visible: hire.visible && page.github.trusted === true; text: page.github.held ? "Allow merging" : "Stop merging"; Accessible.name: page.github.held ? "Allow merging in every project" : "Stop merging in every project"; onClicked: page.jobs.hold(!page.github.held) }
        Link { objectName: "learnt"; x: halt.visible ? halt.x + halt.width + 14 : deliver.visible ? deliver.x + deliver.width + 14 : deliver.x; y: 138; visible: page.learnt > 0; text: "Remembered"; Accessible.name: "What the bots remember"; onClicked: page.recalling = true }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: 40
            y: 84
            spacing: 10
            Pill { objectName: "report"; visible: page.rows.some(job => !page.over(job)); enabled: !page.jobs.busy; text: "How's it going?"; onClicked: page.asking = true }
            Pill { objectName: "add"; visible: page.rows.length > 0 && page.project.ruled && !page.planned; primary: !together.next; text: "Add work"; enabled: page.state.people !== undefined; onClicked: page.go("add") }
        }
        ListView {
            id: list
            objectName: "jobs"
            x: 40
            y: 182
            width: Math.round(parent.width * 0.42)
            height: together.y - y - 12
            clip: true
            spacing: 6
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            focus: true
            model: page.rows.length
            readonly property int place: page.rows.findIndex(entry => entry.id === page.job?.id)
            function follow(): void {
                currentIndex = place
            }
            onPlaceChanged: follow()
            onCountChanged: follow()
            Keys.onUpPressed: page.chosen = page.rows[Math.max(0, place - 1)]?.id ?? 0
            Keys.onDownPressed: page.chosen = page.rows[Math.min(count - 1, place + 1)]?.id ?? 0
            footer: Item {
                width: list.width
                height: (tidy.visible || guide.visible ? 44 : 0) + (tidy.visible && guide.visible ? 28 : 0)
                Link { id: guide; objectName: "guide"; x: 14; y: 12; visible: page.guidable && list.count > 0; enabled: !page.jobs.busy; text: "Teach the app to try this project"; Accessible.name: text; onClicked: page.jobs.introduce() }
                Link { id: tidy; objectName: "tidy"; x: 14; y: guide.visible ? 40 : 12; visible: (page.state.copies?.old ?? 0) > 0; text: "Tidy up old copies"; onClicked: page.tidying = true }
            }
            delegate: Rectangle {
                id: row
                required property int index
                readonly property var modelData: page.rows[index] ?? { id: 0, title: "", owner: "", phase: 0, ending: 0, hold: 0, behind: "", steps: [], strays: [], ready: false, standing: "waiting", reviewer: "", stopping: false }
                readonly property bool current: page.job?.id === modelData.id
                objectName: "job" + modelData.id
                width: list.width
                height: 62
                radius: 16
                opacity: page.over(modelData) ? 0.6 : 1
                color: current ? theme.picked : hover.hovered ? theme.floor : "transparent"
                border.width: current && list.activeFocus ? 2 : 0
                border.color: theme.focusRing
                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.title + ", " + page.status(modelData)
                Image { x: 8; anchors.verticalCenter: parent.verticalCenter; width: 50; height: 50; mipmap: true; source: "art/studio/" + page.pose(row.modelData) + ".png" }
                Copy { x: 66; anchors.bottom: parent.verticalCenter; width: parent.width - 80; elide: Text.ElideRight; font.weight: Font.Medium; text: row.modelData.title }
                Copy {
                    x: 66
                    anchors.top: parent.verticalCenter
                    width: parent.width - 80
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    color: row.modelData.phase === 2 || page.needs(row.modelData) ? theme.attention : theme.quiet
                    text: page.status(row.modelData)
                }
                HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: { page.chosen = row.modelData.id; list.forceActiveFocus() } }
            }
        }
        Column {
            visible: list.count === 0
            anchors.horizontalCenter: parent.horizontalCenter
            y: 182 + Math.max(0, (parent.height - 274 - height) / 2)
            width: Math.min(520, parent.width - 80)
            spacing: 12
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                Repeater {
                    model: [1, 0, 2]
                    Image { required property int modelData; width: 120; height: 120; mipmap: true; source: "art/studio/" + modelData + ".png" }
                }
            }
            Copy { width: parent.width; horizontalAlignment: Text.AlignHCenter; title: true; wrapMode: Text.WordWrap; text: page.state.people !== undefined ? page.unstaffed ? "Who should work on " + page.project.name + "?" : page.project.ruled ? "Three bots, ready to work." : "Turn on " + page.project.name + "'s rules first." : page.state.trouble ?? "Opening" }
            Copy { visible: page.state.people !== undefined; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: theme.quiet; text: page.state.trouble || (!page.project.ruled ? "Rules say what bots must prove." : "One builds, one checks, you decide.") }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: page.state.people !== undefined
                spacing: 10
                Pill { objectName: "ruling"; visible: !page.project.ruled; primary: true; text: "Open its rules"; onClicked: page.rulesWanted(page.project.id) }
                Pill { objectName: "first"; visible: page.project.ruled; primary: true; text: page.planned ? "See the plan" : page.unstaffed ? "Choose your bots" : "Add work"; onClicked: page.go("add") }
                Pill { objectName: "try"; visible: !page.project.real; enabled: !page.jobs.busy; text: "Watch five practice jobs"; onClicked: page.practise() }
            }
            Link { objectName: "guideFirst"; anchors.horizontalCenter: parent.horizontalCenter; visible: page.guidable; enabled: !page.jobs.busy; text: "Teach the app to try this project"; Accessible.name: text; onClicked: page.jobs.introduce() }
        }
        Rectangle {
            id: together
            objectName: "together"
            readonly property string trouble: page.state.people !== undefined ? page.state.trouble ?? "" : ""
            readonly property var clash: page.state.clash ?? []
            readonly property int held: page.state.held ?? 0
            readonly property int waiting: page.state.flowing ? 0 : (page.state.waiting ?? 0) + held
            readonly property int needy: page.needy.length
            readonly property int complete: page.state.complete ?? 0
            readonly property string next: page.github.sending ? "" : page.merged ? (page.proving ? "" : !page.proven ? "again" : page.acceptable ? "accept" : "") : waiting > 0 ? "begin" : needy > 0 ? "seek" : complete > 0 ? "combine" : page.planned ? "plan" : page.links.length ? "visit" : page.sendable ? "send" : page.settled && !page.project.real ? "practise" : ""
            readonly property string tally: [page.trying && page.state.flowing && !page.state.running ? page.trying.about + " This takes a few seconds." : "", page.state.running > 0 ? page.many(page.state.running, "bot") + " working." : "", page.state.checking > 0 ? page.many(page.state.checking, "job") + " being checked." : "", !waiting && page.state.waiting > 0 ? page.many(page.state.waiting, "job") + " waiting." : "", waiting ? page.many(waiting, "job") + (held ? " ready to continue." : " ready to start.") : "", needy ? page.many(needy, "job") + (needy === 1 ? " needs you." : " need you.") : "", complete ? page.many(complete, "job") + " ready to put together." : "", page.state.elsewhere > 0 ? page.many(page.state.elsewhere, "job") + " running in another project." : "", page.drafting ? "Chief is making a plan." : page.planned ? (page.state.plan.own ? "Your" : "Chief's") + " plan is ready for you to check." : "", page.links.length ? page.many(page.links.length, "pull request") + (page.links.length === 1 ? " is" : " are") + " waiting for your review." : page.github.news ? page.github.news : page.sendable ? "Some work on this Mac isn't on GitHub yet." : ""].filter(line => line).join(" ")
            visible: list.count > 0
            x: 40
            width: list.width
            height: visible ? notes.height + 28 : 0
            y: page.height - 92 - height
            radius: 18
            color: trouble || clash.length ? theme.attentionTint : theme.panel
            border.color: trouble || clash.length ? "transparent" : theme.line
            Column {
                id: notes
                x: 18
                y: 14
                width: parent.width - 36
                spacing: 8
                Copy { objectName: "alone"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; Accessible.role: Accessible.StaticText; text: page.github.alone ?? "" }
                Copy {
                    objectName: "news"
                    width: parent.width
                    wrapMode: Text.WordWrap
                    Accessible.role: Accessible.StaticText
                    text: page.github.merging ? "Merging it." : page.github.sending ? "Opening a pull request." : together.trouble ? together.trouble :
                        together.clash.length ? "Two jobs changed " + page.few(together.clash) + " in different ways. Leave one out, then put the rest together." :
                        page.merged && page.project.real && page.acceptable && page.proven ? "Ready to add: " + page.named(page.merged) + ". Your project hasn't changed yet." :
                        page.proving ? (page.request ? "The finished work needs your OK before it runs. Look at it below, then allow it." : "Everything is put together. Trying the finished work.") :
                        page.merged && page.merged.check === 0 && !page.proven ? "Put together, but it isn't proven yet. " + (page.merged.tried?.result === 1 ? page.merged.tried.note : page.merged.tests?.note ?? "") + " Send a job back, or leave one out." :
                        page.merged ? (page.merged.check === 0 ? "Put together and checked: " : "Put together, but the check failed: ") + page.few(page.merged.files) + ". Based on commit " + page.merged.base + "." + (page.outside ? " " + page.outside + (page.outside === 1 ? " job isn't" : " jobs aren't") + " included." : "") + (!page.acceptable ? " These bots are pretend, so it stays out of your project." : " Your project hasn't changed yet.") :
                        together.tally || (page.settled ? page.project.real ? "All done." : "All done." : "Nothing needs you right now.")
                }
                Copy { objectName: "advice"; visible: text !== "" && page.link !== "" && !page.github.sending && !page.github.merging; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: page.github.advice?.[page.link] ?? "" }
                Flow {
                    width: parent.width
                    spacing: 8
                    visible: !page.github.sending && !page.github.merging && (together.next !== "" || page.planned || page.links.length > 0 || page.github.earned === true || !!page.github.alone)
                    Pill { objectName: "begin"; height: 34; visible: together.waiting > 0; primary: together.next === "begin"; enabled: !page.jobs.busy; text: (together.held ? "Continue " : "Start ") + page.many(together.waiting, "job"); onClicked: page.go("start") }
                    Pill { objectName: "seek"; height: 34; visible: together.needy > 0 && !page.merged && !together.waiting; primary: together.next === "seek"; text: page.needs(page.job ?? {}) && together.needy > 1 ? "Next one" : "Show me"; onClicked: page.seek() }
                    Pill { objectName: "combine"; height: 34; visible: !page.merged && together.complete > 0; primary: together.next === "combine"; enabled: !page.jobs.busy; text: "Put together"; onClicked: page.jobs.combine() }
                    Pill { objectName: "accept"; height: 34; visible: !!page.merged && page.acceptable; primary: true; enabled: page.proven && !page.jobs.busy; text: page.github.repo ? "Finish" : "Add to project"; onClicked: page.github.deliver ? page.jobs.offer() : page.github.repo ? page.sending = true : page.jobs.accept() }
                    Pill { objectName: "send"; height: 34; visible: !page.merged && page.sendable && !page.links.length; primary: together.next === "send"; enabled: !page.jobs.busy; text: "Send to GitHub"; onClicked: page.sending = true }
                    Pill { objectName: "merge"; height: 34; visible: page.mergeable; primary: together.next === "visit"; enabled: !page.jobs.busy; text: "Merge it"; onClicked: page.jobs.merge(page.link) }
                    Pill { objectName: "renew"; height: 34; visible: page.link !== "" && !page.merged && (page.github.stale ?? []).includes(page.link); primary: together.next === "visit"; enabled: !page.jobs.busy; text: "Test it again"; onClicked: page.jobs.renew(page.link) }
                    Pill { id: earned; objectName: "earned"; height: 34; visible: page.github.earned === true && !page.links.length && !page.merged; text: "Let the app merge safe work"; onClicked: page.trusting = true }
                    Pill { objectName: "visit"; height: 34; visible: page.link !== ""; primary: together.next === "visit" && !page.mergeable && !(page.github.stale ?? []).includes(page.link); text: "Review it"; onClicked: Qt.openUrlExternally(page.link) }
                    Pill { objectName: "again"; height: 34; visible: !!page.merged && !page.proving && (!page.proven || !page.project.real); enabled: !page.jobs.busy; text: "Put together again"; onClicked: page.jobs.combine() }
                    Pill { objectName: "overlook"; height: 34; visible: !page.proving && !page.proven && page.merged?.tried?.mixed === true; enabled: !page.jobs.busy; text: "It's fine like this"; onClicked: page.jobs.excuse(0) }
                    Pill { objectName: "plan"; height: 34; visible: page.planned; primary: together.next === "plan"; text: "See the plan"; onClicked: page.go("add") }
                    Pill { objectName: "greet"; height: 34; visible: !!page.github.alone; text: "Got it"; onClicked: page.jobs.greet() }
                    Pill { objectName: "practise"; height: 34; visible: page.settled && !page.planned && !page.project.real; enabled: !page.jobs.busy; text: "Practice again"; onClicked: page.practise() }
                }
            }
        }
        Rectangle {
            id: card
            objectName: "card"
            visible: page.job !== null
            anchors.left: list.right
            anchors.leftMargin: 30
            anchors.right: parent.right
            anchors.rightMargin: 40
            y: 182
            height: page.height - y - 92
            radius: 22
            color: theme.panel
            border.color: theme.line
            Scroller {
                id: scroll
                objectName: "cardScroll"
                x: 26
                y: 20
                width: parent.width - 52
                height: (page.wording ? wording.y : actions.y) - y - 10
                contentHeight: words.height
                Column {
                    id: words
                    width: scroll.width
                    spacing: 6
                    Item {
                        width: parent.width
                        height: Math.max(figure.height, heading.height)
                        Image { id: figure; width: page.height < 700 ? 64 : 92; height: width; mipmap: true; source: "art/studio/" + (page.job ? page.pose(page.job) : 4) + ".png" }
                        Column {
                            id: heading
                            anchors.left: figure.right
                            anchors.leftMargin: 16
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 3
                            Copy { width: parent.width; title: true; wrapMode: Text.WordWrap; text: page.job?.title ?? "" }
                            Copy { objectName: "status"; width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: page.job ? page.status(page.job) : "" }
                        }
                    }
                    Copy { objectName: "reason"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; bottomPadding: 6; text: page.job ? page.explain(page.job) : "" }
                    Copy { id: summary; objectName: "note"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; bottomPadding: 6; text: page.job && (page.job.ending === 1 || page.job.ending === 2) ? page.note(page.job) : "" }
                    Permit {
                        objectName: "permitCard"
                        width: parent.width
                        ask: page.request && (page.request.jobs.includes(page.job?.id) || page.request.jobs.includes(0)) ? page.request : null
                        busy: page.jobs.busy
                        onAllowed: texts => page.jobs.permit(texts)
                        onDeclined: page.jobs.later()
                    }
                    Tried {
                        objectName: "tried"
                        width: parent.width
                        bottomPadding: 8
                        job: page.job
                        busy: page.jobs.busy
                        untaught: page.project.real === true && page.state.guided === false
                        onExcused: page.jobs.excuse(page.job.id)
                        onAgain: page.jobs.check(page.job.id)
                    }
                    Checks {
                        objectName: "checks"
                        width: parent.width
                        bottomPadding: 8
                        job: page.job
                        busy: page.jobs.busy
                        onSettled: (rule, part, met) => page.jobs.settle(page.job.id, rule, part, met)
                        tests: page.state.tests ?? ""
                        onForbidden: page.jobs.forbid()
                        onDoubted: page.rulesWanted(page.project.id)
                        onTicked: (step, worked) => page.jobs.tick(page.job.id, step, worked)
                    }
                    Link { objectName: "details"; visible: page.job !== null; text: page.detailed ? "Hide details" : "Details"; onClicked: page.detailed = !page.detailed }
                    Repeater {
                        model: !page.detailed ? [] : [["Task", page.job?.goal || "None written"], ["Model", page.job?.maker ? page.engine(page.job) : ""], ["Used", page.bill(page.job?.used ?? [])], ["Files", page.job?.paths.join(", ") ?? ""], ["Done when", (page.job?.expects ?? []).join("\n"), page.job?.phase === 3], ["Rules", page.job?.revision ? page.project.name + ", version " + page.job.revision : "Set when it starts"]].filter(fact => fact[1] && !fact[2])
                        Item {
                            id: fact
                            required property var modelData
                            width: words.width
                            height: value.height + 2
                            Copy { width: 76; color: theme.quiet; text: fact.modelData[0] }
                            Copy { id: value; x: 80; width: parent.width - 80; wrapMode: Text.Wrap; text: fact.modelData[1] }
                        }
                    }
                    Copy { visible: page.detailed; topPadding: 8; font.weight: Font.Medium; text: "What happened" }
                    Repeater {
                        model: page.detailed ? page.job?.story.length ?? 0 : 0
                        Copy {
                            required property int index
                            width: words.width
                            visible: text !== summary.text
                            wrapMode: Text.WordWrap
                            font.pixelSize: 13
                            color: theme.quiet
                            text: page.job?.story[index] ? page.told(page.job.story[index]) : ""
                        }
                    }
                }
            }
            Column {
                id: wording
                x: 26
                width: parent.width - 52
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 20
                spacing: 8
                visible: page.wording
                Field { id: plea; objectName: "plea"; width: parent.width; maximumLength: 400; placeholderText: page.wishful ? "What should be different?" : "What was wrong with it?"; onVisibleChanged: if (!visible) clear(); onAccepted: page.send(text); Keys.onEscapePressed: page.wishing = 0 }
                Row {
                    spacing: 8
                    Pill { objectName: "sendWish"; height: 36; primary: true; enabled: !page.jobs.busy && plea.text.trim() !== ""; text: page.wishful ? "Send back" : "Save"; onClicked: page.send(plea.text) }
                    Pill { objectName: "neverMind"; height: 36; text: "Never mind"; onClicked: page.wishing = 0 }
                }
            }
            Flow {
                id: actions
                visible: !page.wording
                x: 26
                width: parent.width - 52
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 20
                spacing: 8
                Pill { objectName: "pause"; height: 36; visible: page.job?.phase === 1; enabled: !page.job?.stopping; text: "Pause"; onClicked: page.jobs.pause(page.job.id) }
                Repeater {
                    model: page.job?.others ?? []
                    Pill {
                        required property var modelData
                        objectName: "shift" + modelData.id
                        height: 36
                        primary: true
                        enabled: !page.jobs.busy
                        text: "Continue with " + modelData.name
                        onClicked: page.jobs.shift(page.job.id, modelData.id)
                    }
                }
                Pill { objectName: "resume"; height: 36; visible: page.job?.phase === 2 && page.job?.welcome !== false; enabled: !page.jobs.busy; primary: !page.job?.others?.length; text: page.job?.others?.length ? "Try " + page.job.maker + " again" : "Continue"; onClicked: page.jobs.resume(page.job.id) }
                Pill { objectName: "widen"; height: 36; visible: page.job?.phase === 3 && page.job?.ending === 1 && page.job?.strays.length > 0; enabled: !page.jobs.busy; primary: true; text: "Allow these files"; onClicked: page.jobs.widen(page.job.id) }
                Pill { objectName: "redo"; height: 36; visible: page.job?.ending === 1 && page.job.standing !== "checking" && page.job.proof.some(rule => rule.parts.some(part => part.result === 1 || rule.check === 2 && part.result === 2 && part.note !== "")) || page.job?.ending === 1 && page.job.standing !== "checking" && page.job.tried?.result === 1; enabled: !page.jobs.busy; primary: page.job?.standing === "broken"; text: "Send back"; onClicked: page.jobs.redo(page.job.id) }
                Pill { objectName: "trust"; height: 36; visible: page.job?.phase === 3 && page.job?.ending === 2; enabled: !page.jobs.busy; primary: true; text: "Have it checked"; onClicked: page.jobs.check(page.job.id) }
                Pill { objectName: "retry"; height: 36; visible: page.job?.phase === 3 && page.job?.ending === 2; enabled: !page.jobs.busy; text: "Try again"; onClicked: page.jobs.redo(page.job.id) }
                Pill { objectName: "recheck"; height: 36; visible: ["unchecked", "asking"].includes(page.job?.standing ?? ""); enabled: !page.jobs.busy; primary: page.job?.standing === "unchecked"; text: "Check again"; onClicked: page.jobs.check(page.job.id) }
                Pill {
                    objectName: "handOver"
                    height: 36
                    readonly property var spare: (page.state.people ?? []).filter(name => name !== page.job?.owner && !(page.job?.contributors ?? []).includes(name))
                    readonly property string next: page.job?.phase === 2 && spare.length > 1 ? spare[0] : ""
                    visible: next !== ""
                    enabled: !page.jobs.busy
                    text: "Give it to another bot"
                    onClicked: page.jobs.hand(page.job.id, next)
                }
                Pill { objectName: "reword"; height: 36; visible: page.wishful; enabled: !page.jobs.busy; text: "Ask for a change"; onClicked: { page.wishing = page.job.id; plea.forceActiveFocus() } }
                Pill { objectName: "explain"; height: 36; visible: page.job?.unexplained === true; enabled: !page.jobs.busy; text: "Say what was wrong"; onClicked: { page.wishing = page.job.id; plea.forceActiveFocus() } }
                Pill { objectName: "undo"; height: 36; visible: page.reversal !== null; enabled: !page.jobs.busy; text: "Undo it"; onClicked: page.jobs.undo(page.job.id) }
                Pill { objectName: "drop"; height: 36; visible: !!page.job && page.job.phase !== 1 && page.job.ending !== 7 && !page.over(page.job); enabled: !page.jobs.busy; text: "Leave out"; onClicked: page.jobs.drop(page.job.id) }
            }
        }
    }
    Loader {
        id: compose
        anchors.fill: parent
        active: page.adding
        focus: page.adding
        sourceComponent: Compose {
            objectName: "compose"
            jobs: page.jobs
            focus: true
            onRulesWanted: project => { page.adding = false; page.rulesWanted(project) }
            onClosed: { page.adding = false; list.forceActiveFocus() }
        }
        onLoaded: (item as Item).forceActiveFocus()
    }
    Sheet {
        id: past
        objectName: "past"
        anchors.fill: parent
        shown: page.recalling
        onDismissed: { page.recalling = false; list.forceActiveFocus() }
        source: Lessons {
            jobs: page.jobs
            onClosed: past.dismissed()
            onVisited: job => { page.chosen = job; past.dismissed() }
        }
    }
    Sheet {
        id: sheet
        objectName: "sheet"
        anchors.fill: parent
        shown: page.asking
        onDismissed: { page.asking = false; list.forceActiveFocus() }
        source: Update {
            jobs: page.jobs
            onClosed: sheet.dismissed()
            onVisited: job => { page.chosen = job; sheet.dismissed() }
        }
    }
    Sheet {
        id: attic
        anchors.fill: parent
        shown: page.tidying
        onDismissed: { page.tidying = false; list.forceActiveFocus() }
        source: Tidy { jobs: page.jobs; onClosed: attic.dismissed() }
    }
    Sheet {
        id: offer
        anchors.fill: parent
        shown: page.hiring
        onDismissed: { page.hiring = false; page.wanted = ""; list.forceActiveFocus() }
        source: Hire {
            project: page.project.name
            makers: page.makers
            onClosed: offer.dismissed()
            onAgreed: ids => {
                const step = page.wanted
                page.jobs.hire(ids)
                offer.dismissed()
                if (!ids.length)
                    return
                page.wanted = step
                page.hired = page.project.picked === false
                page.settle()
            }
        }
    }
    Sheet {
        id: parcel
        anchors.fill: parent
        shown: page.sending
        onDismissed: { page.sending = false; list.forceActiveFocus() }
        source: Send {
            repo: page.github.repo ?? ""
            files: new Set([...(page.github.files ?? []), ...(page.merged?.files ?? [])]).size
            adding: !!page.merged
            onClosed: parcel.dismissed()
            onKept: { page.jobs.accept(); parcel.dismissed() }
            onAgreed: {
                if (adding)
                    page.jobs.offer()
                else
                    page.jobs.send()
                parcel.dismissed()
            }
        }
    }
    Sheet {
        id: route
        anchors.fill: parent
        shown: page.reaching
        onDismissed: { page.reaching = false; page.hired = false; page.wanted = ""; list.forceActiveFocus() }
        source: Reach {
            project: page.project.name
            repo: !!page.github.repo
            settled: page.project.picked === true
            reach: page.project.reach ?? 0
            onClosed: route.dismissed()
            onChosen: reach => {
                page.jobs.extend(reach)
                page.reaching = false
                page.hired = false
                page.proceed()
            }
        }
    }
    Sheet {
        anchors.fill: parent
        shown: page.trusting
        onDismissed: { page.trusting = false; list.forceActiveFocus() }
        source: Trust {
            project: page.project.name
            record: page.github.record ?? {}
            onChosen: on => {
                page.jobs.trust(on)
                page.trusting = false
            }
        }
    }
}
