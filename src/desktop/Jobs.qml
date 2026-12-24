pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property var jobs
    readonly property var state: jobs.state
    readonly property var rows: (state.jobs ?? []).map((job, order) => ({ job, order })).sort((a, b) => Number(over(a.job)) - Number(over(b.job)) || a.order - b.order).map(entry => entry.job)
    property int chosen: 0
    readonly property var job: rows.find(entry => entry.id === chosen) ?? rows[0] ?? null
    readonly property var merged: state.merged?.space ? state.merged : null
    readonly property int outside: merged ? rows.filter(entry => !over(entry) && !merged.jobs.includes(entry.id)).length : 0
    property bool adding: false
    property bool talking: false
    readonly property var statuses: ({ checking: " is checking it", strayed: "Changed files it wasn't given", done: "Done and checked", warned: "Done, with a warning", asking: "Needs your answer", ticking: "Waiting for your checklist", broken: "Broke a rule", unchecked: "Done, but not checked" })
    readonly property var reasons: ({ checking: "A bot that didn't do this work is reading the change.", done: "Every rule is met.", warned: "Everything required is met. There's a warning below.", asking: "The reviewer isn't sure, so it's up to you.", ticking: "Go through your steps below.", broken: "Send it back to be fixed, or disagree below.", unchecked: "A check didn't finish. Check again, or decide yourself." })
    function over(job: var): bool {
        return job.ending >= 5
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
            return job.ending === 3 ? 4 : 5
        if (job.ending !== 1)
            return job.ending === 6 ? 4 : job.ending === 5 ? 2 : 3
        return job.standing === "checking" ? 1 : job.ready ? 2 : ["strayed", "asking", "ticking"].includes(job.standing) ? 0 : 3
    }
    function practise(): void {
        jobs.addPractice()
        jobs.start()
    }
    function status(job: var): string {
        if (job.phase === 0)
            return job.hold === 2 ? "Waiting for \"" + job.behind + "\"" : job.hold === 1 ? "Waiting for a free spot" : "Ready to start"
        if (job.phase === 1)
            return job.stopping ? "Pausing" : job.steps.length ? job.steps[job.steps.length - 1] : "Starting"
        if (job.phase === 2)
            return job.ending === 3 ? "Paused" : "Stopped unexpectedly"
        if (job.ending === 1)
            return (job.standing === "checking" ? job.reviewer : "") + statuses[job.standing]
        return job.ending === 5 ? "In the project" : job.ending === 6 ? "Left out" : "Couldn't finish"
    }
    function explain(job: var): string {
        if (job.phase === 0)
            return job.hold === 2 ? "Both jobs use the same file, so they take turns." : job.hold === 1 ? page.state.limit === 1 ? "One job runs at a time." : page.state.limit + " jobs can run at once." : page.state.flowing ? "It starts as soon as it can." : "Press Start jobs when you're ready."
        if (job.phase === 1)
            return "Working in its own copy of the project."
        if (job.phase === 2)
            return (job.ending === 3 ? "" : "The agent stopped before it reported back. ") + "Its files are safe. Continue, or hand it to someone else."
        if (job.ending === 1)
            return job.standing === "strayed" ? "It also changed " + few(job.strays) + ". Allow that, or leave the job out." : reasons[job.standing]
        return job.ending === 5 ? "You added this work to the practice project." : job.ending === 6 ? "Its files are kept in its own folder, not in the project." : "The agent said it couldn't do this. Leave it out and try a new job."
    }
    function told(entry: var): string {
        const words = { "created": "added this job", "worked": "started working", "stopped": "paused", "finished": "finished", "failed": "couldn't finish", "lost": "stopped unexpectedly", "interrupted": "was cut off when the app closed", "handed over": "handed it over", "took over": "took over", "allowed more files": "allowed the extra files", "left out": "left it out", "suggested": "suggested this job", "checked": "checked it", "could not check": "couldn't finish checking it", "answered": "settled a check", "sent back": "sent it back", "accepted": "added it to the project" }
        return entry.who + " " + (words[entry.event] ?? entry.event)
    }
    onVisibleChanged: if (visible) jobs.open()
    Component.onCompleted: if (visible) jobs.open()
    Theme { id: theme }
    Item {
        id: main
        anchors.fill: parent
        visible: !page.talking
        Copy { x: 40; y: 84; text: "Practice jobs."; hero: true }
        Copy { x: 41; y: 136; width: parent.width - 82; elide: Text.ElideRight; text: "Pretend agents write small files on this Mac. No AI service is used, so it's free to try."; font.pixelSize: 16; color: theme.quiet }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: 40
            y: 84
            spacing: 10
            Chip {
                objectName: "limit"
                toggles: false
                anchors.verticalCenter: parent.verticalCenter
                visible: page.state.limit !== undefined
                enabled: !page.jobs.busy
                text: page.state.limit + " at once"
                Accessible.description: "Changes how many jobs run at the same time"
                onClicked: page.jobs.allow(page.state.limit % page.state.most + 1)
            }
            Pill { objectName: "chief"; text: "Ask Chief"; enabled: page.state.people !== undefined; onClicked: page.talking = true }
            Pill { objectName: "newJob"; text: "New job"; enabled: page.state.people !== undefined; onClicked: page.adding = true }
            Pill {
                objectName: "begin"
                readonly property bool empty: !page.rows.some(job => !page.over(job) && job.ending !== 2)
                primary: true
                visible: page.rows.length > 0
                text: empty ? "Practice again" : "Start jobs"
                enabled: !page.jobs.busy && page.state.people !== undefined && (empty || (!page.state.flowing && page.state.waiting > 0))
                onClicked: empty ? page.practise() : page.jobs.start()
            }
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
                Accessible.name: modelData.title + ", " + modelData.owner + ", " + page.status(modelData)
                Image { x: 8; anchors.verticalCenter: parent.verticalCenter; width: 50; height: 50; mipmap: true; source: "art/studio/" + page.pose(row.modelData) + ".png" }
                Copy { x: 66; anchors.bottom: parent.verticalCenter; width: parent.width - 80; elide: Text.ElideRight; font.weight: Font.Medium; text: row.modelData.title }
                Copy {
                    x: 66
                    anchors.top: parent.verticalCenter
                    width: parent.width - 80
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    color: row.modelData.phase === 2 || (row.modelData.phase === 3 && !page.over(row.modelData) && !row.modelData.ready && row.modelData.standing !== "checking") ? theme.attention : theme.quiet
                    text: row.modelData.owner + ", " + page.status(row.modelData).replace(/^[A-Z](?=[a-z])/, letter => letter.toLowerCase())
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
            Copy { width: parent.width; horizontalAlignment: Text.AlignHCenter; title: true; wrapMode: Text.WordWrap; text: page.state.people !== undefined ? "Three bots, five jobs, one shared project." : page.state.trouble ?? "Opening" }
            Copy { visible: page.state.people !== undefined; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: theme.quiet; text: page.state.trouble || "Another bot checks each job when it's done. Some won't go to plan, and you decide what to keep." }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: page.state.people !== undefined
                spacing: 10
                Pill { objectName: "try"; enabled: !page.jobs.busy; primary: true; text: "Try it"; onClicked: page.practise() }
                Pill { text: "Ask Chief"; onClicked: page.talking = true }
            }
        }
        Rectangle {
            id: together
            objectName: "together"
            readonly property string trouble: page.state.people !== undefined ? page.state.trouble ?? "" : ""
            readonly property var clash: page.state.clash ?? []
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
                Copy {
                    objectName: "news"
                    width: parent.width
                    wrapMode: Text.WordWrap
                    Accessible.role: Accessible.StaticText
                    text: together.trouble ? together.trouble :
                        together.clash.length ? "Two jobs changed " + page.few(together.clash) + " in different ways. Leave one out, then put the rest together." :
                        page.merged ? (page.merged.check === 0 ? "Put together and checked: " : "Put together, but the check failed: ") + page.few(page.merged.files) + ". Based on commit " + page.merged.base + "." + (page.outside ? " " + page.outside + (page.outside === 1 ? " job isn't" : " jobs aren't") + " included." : "") + " Your project hasn't changed yet." :
                        page.state.complete > 0 ? page.state.complete + (page.state.complete === 1 ? " job is" : " jobs are") + " ready to put together." :
                        "Finished jobs can be put together here."
                }
                Row {
                    spacing: 8
                    Pill { objectName: "combine"; height: 34; visible: !page.merged; primary: page.state.complete > 0; enabled: page.state.complete > 0 && !page.jobs.busy; text: "Put together"; onClicked: page.jobs.combine() }
                    Pill { objectName: "accept"; height: 34; visible: !!page.merged; primary: true; enabled: page.merged?.check === 0 && !page.jobs.busy; text: "Add to project"; onClicked: page.jobs.accept() }
                    Pill { objectName: "again"; height: 34; visible: !!page.merged; enabled: !page.jobs.busy; text: "Put together again"; onClicked: page.jobs.combine() }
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
                height: actions.y - y - 10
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
                    Copy { objectName: "reason"; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; bottomPadding: 6; text: page.job ? page.explain(page.job) : "" }
                    Checks {
                        objectName: "checks"
                        width: parent.width
                        bottomPadding: 8
                        job: page.job
                        busy: page.jobs.busy
                        onSettled: (rule, part, met) => page.jobs.settle(page.job.id, rule, part, met)
                        onTicked: (step, worked) => page.jobs.tick(page.job.id, step, worked)
                    }
                    Repeater {
                        model: [["Goal", page.job?.goal || "None written"], ["Agent", page.job?.owner ?? ""], ["Files", page.job?.paths.join(", ") ?? ""], ["Done when", (page.job?.expects ?? []).join("\n"), page.job?.phase === 3], ["Rules", page.job?.revision ? "Practice, version " + page.job.revision : "Set when it starts"]].filter(fact => fact[1] && !fact[2])
                        Item {
                            id: fact
                            required property var modelData
                            width: words.width
                            height: value.height + 2
                            Copy { width: 76; color: theme.quiet; text: fact.modelData[0] }
                            Copy { id: value; x: 80; width: parent.width - 80; wrapMode: Text.Wrap; text: fact.modelData[1] }
                        }
                    }
                    Copy { topPadding: 8; font.weight: Font.Medium; text: "What happened" }
                    Repeater {
                        model: page.job?.story.length ?? 0
                        Copy {
                            required property int index
                            width: words.width
                            wrapMode: Text.WordWrap
                            font.pixelSize: 13
                            color: theme.quiet
                            text: page.job?.story[index] ? page.told(page.job.story[index]) : ""
                        }
                    }
                }
            }
            Flow {
                id: actions
                x: 26
                width: parent.width - 52
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 20
                spacing: 8
                Pill { objectName: "pause"; height: 36; visible: page.job?.phase === 1; enabled: !page.job?.stopping; text: "Pause"; onClicked: page.jobs.pause(page.job.id) }
                Pill { objectName: "resume"; height: 36; visible: page.job?.phase === 2; enabled: !page.jobs.busy; primary: true; text: "Continue"; onClicked: page.jobs.resume(page.job.id) }
                Pill { objectName: "widen"; height: 36; visible: page.job?.phase === 3 && page.job?.ending === 1 && page.job?.strays.length > 0; enabled: !page.jobs.busy; primary: true; text: "Allow these files"; onClicked: page.jobs.widen(page.job.id) }
                Pill { objectName: "redo"; height: 36; visible: page.job?.ending === 1 && page.job.standing !== "checking" && page.job.proof.some(rule => rule.parts.some(part => part.result === 1)); enabled: !page.jobs.busy; primary: page.job?.standing === "broken"; text: "Send back"; onClicked: page.jobs.redo(page.job.id) }
                Pill { objectName: "recheck"; height: 36; visible: page.job?.standing === "unchecked"; enabled: !page.jobs.busy; primary: true; text: "Check again"; onClicked: page.jobs.check(page.job.id) }
                Repeater {
                    model: page.job && (page.job.phase === 0 || page.job.phase === 2) ? page.state.people.filter(name => name !== page.job.owner) : []
                    Pill {
                        required property string modelData
                        objectName: "hand" + modelData
                        height: 36
                        enabled: !page.jobs.busy
                        text: "Hand to " + modelData
                        onClicked: page.jobs.hand(page.job.id, modelData)
                    }
                }
                Pill { objectName: "drop"; height: 36; visible: !!page.job && page.job.phase !== 1 && !page.over(page.job); enabled: !page.jobs.busy; text: "Leave out"; onClicked: page.jobs.drop(page.job.id) }
            }
        }
    }
    Loader {
        id: chief
        anchors.fill: parent
        active: page.talking
        focus: page.talking
        sourceComponent: Chief {
            objectName: "chiefPage"
            jobs: page.jobs
            focus: true
            onClosed: { page.talking = false; list.forceActiveFocus() }
            onVisited: job => { page.chosen = job; page.talking = false; list.forceActiveFocus() }
        }
        onLoaded: (item as Item).forceActiveFocus()
    }
    Sheet {
        id: sheet
        objectName: "sheet"
        anchors.fill: parent
        shown: page.adding
        readonly property int count: page.rows.length
        onCountChanged: page.adding = false
        onDismissed: { page.adding = false; list.forceActiveFocus() }
        source: FocusScope {
            id: sheetForm
            property bool sent: false
            function submit(): void {
                if (!form.complete)
                    return
                sent = true
                page.jobs.add(form.read())
            }
            implicitHeight: body.height
            Accessible.role: Accessible.Dialog
            Accessible.name: "New practice job"
            Column {
                id: body
                width: parent.width
                spacing: 12
                Copy { title: true; font.pixelSize: 26; text: "New practice job" }
                JobForm { id: form; width: parent.width; people: page.state.people; onSubmitted: sheetForm.submit(); Component.onCompleted: start() }
                Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: sheetForm.sent && page.state.trouble ? theme.attention : theme.quiet; text: sheetForm.sent && page.state.trouble ? page.state.trouble : "It gets its own copy. Nothing reaches the project until you add it." }
                Row {
                    spacing: 10
                    Pill { objectName: "addJob"; primary: true; text: "Add job"; enabled: form.complete && !page.jobs.busy; onClicked: sheetForm.submit() }
                    Pill { text: "Cancel"; onClicked: sheet.dismissed() }
                }
            }
        }
    }
}
