pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: page
    required property var jobs
    property int chosen: 0
    property int slide: 0
    property int showing: -1
    property string pointed: ""
    property point spot: Qt.point(0, 0)
    property bool touched: false
    readonly property var job: (jobs.state.jobs ?? []).find(one => one.id === chosen) ?? null
    readonly property var opened: jobs.state.opened?.job === chosen ? jobs.state.opened : null
    readonly property var files: opened?.files ?? []
    readonly property string place: jobs.state.project?.name ?? ""
    readonly property var tried: job?.tried ?? ({})
    readonly property var items: tried.items ?? []
    readonly property var seen: items.filter(one => one.picture || one.printed)
    readonly property var shot: seen[slide] ?? null
    readonly property var github: jobs.state.github ?? ({})
    readonly property string link: job?.link ?? ""
    readonly property bool mergeable: link !== "" && (github.safe ?? []).includes(link)
    readonly property bool askable: !!job && !!job.maker && job.phase === 3 && (job.ending === 1 && !["checking", "ruleless"].includes(job.standing) || job.ending === 7)
    readonly property bool wide: width > 860
    readonly property string advice: github.advice?.[link] ?? ""
    readonly property string status: !job ? "" : job.ending === 5 ? "This work is in the project." : job.ending === 6 ? "This was left out." : advice || ({ done: "Tested and reviewed. Nothing is left to check.", warned: "Everything required is met, with a warning.", asking: "The reviewer isn't sure, so it's up to you.", ticking: "Your checklist is waiting.", permit: "The app needs your OK before it runs the tests.", broken: "Something doesn't work yet.", untested: "The app couldn't run any tests here.", unchecked: "Something still has to be proven.", checking: "It's still being checked.", strayed: "It also changed files it wasn't given." }[job.standing] ?? "")
    readonly property bool worrying: !!job && job.ending !== 5 && !mergeable && !["done", "checking"].includes(job.standing)
    readonly property var tests: {
        const all = items.map(one => ({ text: one.title, good: one.result === 0, bad: one.result === 1, aside: one.note || one.change || (one.result === 0 ? "" : "not sure") }))
        for (const rule of job?.proof ?? [])
            for (const part of rule.parts)
                all.push({ text: part.text || (rule.check === 2 ? "The project's own tests" : "The project's rules"), good: part.result === 0, bad: part.result === 1, aside: part.result === 0 ? rule.judged ? "checked by a reviewer who didn't build it" : "" : part.note })
        for (const promise of tried.untested ?? [])
            all.push({ text: promise, good: false, bad: false, aside: "nobody tried this" })
        return all
    }
    signal closed
    signal detailed(int job)
    signal added
    function open(id: int): void {
        chosen = id
        slide = 0
        showing = -1
        pointed = ""
        touched = false
        jobs.unfold(id)
    }
    function wish(words: string): void {
        pointed = ""
        showing = -1
        jobs.redo(chosen, words)
        closed()
    }
    function returned(): void {
        if (touched && askable) {
            touched = false
            jobs.check(chosen)
            jobs.unfold(chosen)
        }
    }
    Keys.onEscapePressed: pointed ? pointed = "" : closed()
    Theme { id: theme }
    Scroller {
        id: scroll
        anchors.fill: parent
        contentHeight: all.height + 96
        Column {
            id: all
            x: 40
            y: 30
            width: Math.min(1080, scroll.width - 80)
            spacing: 8
            Row {
                spacing: 8
                Link { objectName: "back"; focus: true; text: "Needs you"; onClicked: page.closed() }
                Copy { font.pixelSize: 13; color: theme.quiet; anchors.verticalCenter: parent.verticalCenter; text: "›  " + page.place }
            }
            Item {
                width: parent.width
                height: Math.max(heading.height, 44)
                Column {
                    id: heading
                    width: acts.x - 24
                    spacing: 4
                    Copy { objectName: "lookTitle"; width: parent.width; wrapMode: Text.WordWrap; title: true; font.pixelSize: 30; text: page.job?.title ?? "" }
                    Copy { objectName: "lookStatus"; width: parent.width; wrapMode: Text.WordWrap; color: page.worrying ? theme.attention : theme.quiet; text: page.status }
                }
                Row {
                    id: acts
                    anchors.right: parent.right
                    y: 4
                    spacing: 8
                    Pill { objectName: "lookAsk"; visible: page.askable; enabled: !page.jobs.busy; text: "Ask for a change"; onClicked: page.pointed = page.pointed === "all" ? "" : "all" }
                    Pill { objectName: "lookMerge"; visible: page.mergeable; primary: true; enabled: !page.jobs.busy; text: "Merge it"; onClicked: { page.jobs.merge(page.link); page.closed() } }
                    Pill { objectName: "lookGitHub"; visible: page.link !== "" && !page.mergeable; primary: true; text: "Open on GitHub"; onClicked: Qt.openUrlExternally(page.link) }
                }
            }
            Loader { active: page.pointed === "all"; visible: active; width: parent.width; sourceComponent: Plea { about: "this work"; busy: page.jobs.busy; onClosed: page.pointed = ""; onSent: words => page.wish(words) } }
            Item { width: 1; height: 8 }
            Row {
                id: shots
                objectName: "shots"
                visible: !!page.shot?.picture
                width: parent.width
                spacing: 14
                readonly property bool pair: !!page.shot?.earlier
                Repeater {
                    model: shots.pair ? ["Before", "Now"] : ["Now"]
                    Column {
                        id: frame
                        required property string modelData
                        readonly property bool now: modelData === "Now"
                        width: (shots.width - (shots.pair ? 14 : 0)) / (shots.pair ? 2 : 1)
                        spacing: 6
                        Copy { visible: shots.pair; font.pixelSize: 13; color: theme.quiet; text: frame.modelData }
                        Rectangle {
                            id: glass
                            objectName: "glass" + frame.modelData
                            width: parent.width
                            height: Math.min(Math.round(width * (image.implicitWidth > 0 ? image.implicitHeight / image.implicitWidth : 0.625)), 460)
                            radius: 14
                            color: theme.panel
                            border.color: theme.line
                            Accessible.role: Accessible.Graphic
                            Accessible.name: (frame.now ? "How it looks now: " : "How it looked before: ") + (page.shot?.title ?? "")
                            Image {
                                id: image
                                anchors.fill: parent
                                anchors.margins: 6
                                asynchronous: true
                                mipmap: true
                                fillMode: Image.PreserveAspectFit
                                sourceSize.width: 1280
                                source: (path => path ? "file://" + encodeURI(path) : "")(frame.now ? page.shot?.picture : page.shot?.earlier)
                                HoverHandler { enabled: frame.now && page.askable; cursorShape: Qt.CrossCursor }
                                TapHandler {
                                    enabled: frame.now && page.askable
                                    onTapped: event => {
                                        const x = (event.position.x - (image.width - image.paintedWidth) / 2) / image.paintedWidth
                                        const y = (event.position.y - (image.height - image.paintedHeight) / 2) / image.paintedHeight
                                        if (x < 0 || y < 0 || x > 1 || y > 1)
                                            return
                                        page.spot = Qt.point(x, y)
                                        page.pointed = "picture"
                                    }
                                }
                                Rectangle {
                                    objectName: "spot"
                                    visible: frame.now && page.pointed === "picture"
                                    x: (image.width - image.paintedWidth) / 2 + page.spot.x * image.paintedWidth - width / 2
                                    y: (image.height - image.paintedHeight) / 2 + page.spot.y * image.paintedHeight - height / 2
                                    width: 22
                                    height: 22
                                    radius: 11
                                    color: Qt.alpha(theme.focusRing, 0.35)
                                    border.width: 3
                                    border.color: theme.focusRing
                                }
                            }
                        }
                    }
                }
            }
            Rectangle {
                objectName: "print"
                visible: !page.shot?.picture && !!page.shot?.printed
                width: parent.width
                height: visible ? said.height + 32 : 0
                radius: 14
                color: theme.panel
                border.color: theme.line
                Copy { id: said; x: 18; y: 16; width: parent.width - 36; code: true; wrapMode: Text.WrapAnywhere; maximumLineCount: 14; elide: Text.ElideRight; text: page.shot?.printed ?? "" }
            }
            Item {
                visible: page.shot !== null
                width: parent.width
                height: 30
                Copy { objectName: "caption"; width: parent.width - dots.width - 20; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; anchors.verticalCenter: parent.verticalCenter; text: (page.shot?.title ?? "") + (page.askable && page.shot?.picture ? ". Click the picture to ask for a change." : "") }
                Row {
                    id: dots
                    visible: page.seen.length > 1
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4
                    Glyph { objectName: "earlierShot"; enabled: page.slide > 0; text: "Previous"; drawing: "M12 4l-6 6l6 6"; onClicked: { page.slide--; page.pointed = "" } }
                    Copy { anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 13; color: theme.quiet; text: (page.slide + 1) + " of " + page.seen.length }
                    Glyph { objectName: "laterShot"; enabled: page.slide < page.seen.length - 1; text: "Next"; drawing: "M8 4l6 6l-6 6"; onClicked: { page.slide++; page.pointed = "" } }
                }
            }
            Loader { active: page.pointed === "picture"; visible: active; width: parent.width; sourceComponent: Plea { about: "this spot on the picture"; busy: page.jobs.busy; onClosed: page.pointed = ""; onSent: words => page.wish("On the picture of \"" + (page.shot?.title ?? "") + "\", about " + Math.round(page.spot.x * 100) + "% from the left and " + Math.round(page.spot.y * 100) + "% from the top: " + words) } }
            Rectangle {
                objectName: "untried"
                visible: page.job !== null && page.shot === null
                width: parent.width
                height: visible ? gap.height + 28 : 0
                radius: 14
                color: page.items.length ? theme.panel : theme.attentionTint
                border.width: page.items.length ? 1 : 0
                border.color: theme.line
                Copy { id: gap; x: 18; y: 14; width: parent.width - 36; wrapMode: Text.WordWrap; color: page.items.length ? theme.quiet : theme.attention; text: page.items.length ? "There's no picture, because this can't be seen on a page. What was tried is below." : "Nobody has tried this like a user yet, so there's no picture." + (page.tried.note ? " " + page.tried.note : "") }
            }
            Rectangle { width: parent.width; height: 1; color: theme.line }
            Grid {
                id: facts
                width: parent.width
                topPadding: 10
                columns: page.wide ? 2 : 1
                columnSpacing: 40
                rowSpacing: 24
                readonly property real each: page.wide ? (width - 40) / 2 : width
                Column {
                    width: facts.each
                    spacing: 4
                    Copy { title: true; font.pixelSize: 20; bottomPadding: 6; text: "What was tested" }
                    Copy { visible: page.tests.length === 0; width: parent.width; wrapMode: Text.WordWrap; color: theme.attention; text: "Nothing was tested." }
                    Repeater {
                        model: page.tests.length
                        Column {
                            id: test
                            required property int index
                            readonly property var entry: page.tests[index] ?? ({ text: "", aside: "" })
                            width: facts.each
                            Rectangle {
                                objectName: "test" + test.index
                                width: parent.width
                                height: body.height + 12
                                radius: 10
                                color: over.hovered && page.askable ? Qt.alpha(theme.picked, 0.6) : "transparent"
                                border.width: activeFocus ? 2 : 0
                                border.color: theme.focusRing
                                activeFocusOnTab: page.askable
                                Accessible.role: page.askable ? Accessible.Button : Accessible.StaticText
                                Accessible.name: test.entry.text + ", " + (test.entry.good ? "works" : test.entry.bad ? "doesn't work" : "not proven")
                                function press(): void {
                                    if (page.askable)
                                        page.pointed = page.pointed === "test" + test.index ? "" : "test" + test.index
                                }
                                Accessible.onPressAction: press()
                                Keys.onReturnPressed: press()
                                Keys.onSpacePressed: press()
                                Rectangle {
                                    x: 2
                                    y: 7
                                    width: 20
                                    height: 20
                                    radius: 10
                                    color: test.entry.good ? "#35c08b" : test.entry.bad ? theme.danger : "#f0a13a"
                                    Copy { anchors.centerIn: parent; font.pixelSize: 12; font.weight: Font.Bold; color: "#ffffff"; text: test.entry.good ? "✓" : test.entry.bad ? "✕" : "?" }
                                }
                                Column {
                                    id: body
                                    x: 32
                                    y: 6
                                    width: parent.width - 40
                                    Copy { width: parent.width; wrapMode: Text.WordWrap; text: test.entry.text }
                                    Copy { visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; maximumLineCount: 3; elide: Text.ElideRight; font.pixelSize: 13; color: theme.quiet; text: test.entry.aside ?? "" }
                                }
                                HoverHandler { id: over; cursorShape: page.askable ? Qt.PointingHandCursor : Qt.ArrowCursor }
                                TapHandler { onTapped: parent.press() }
                            }
                            Loader { active: page.pointed === "test" + test.index; visible: active; width: parent.width; sourceComponent: Plea { about: test.entry.text; busy: page.jobs.busy; onClosed: page.pointed = ""; onSent: words => page.wish("About \"" + test.entry.text.slice(0, 160) + "\": " + words) } }
                        }
                    }
                    Link { objectName: "details"; topPadding: 8; text: "See every check"; onClicked: page.detailed(page.chosen) }
                }
                Column {
                    width: facts.each
                    spacing: 2
                    Copy { objectName: "count"; title: true; font.pixelSize: 20; bottomPadding: 6; text: !page.opened ? "Reading the changes" : !page.opened.known ? "Files changed" : page.files.length === 1 ? "1 file changed" : page.files.length + " files changed" }
                    Copy { visible: page.opened !== null && !page.opened.known; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: page.link ? "The app can't read these changes here. They're on GitHub." : "The app can't read these changes any more." }
                    Repeater {
                        model: page.files.length
                        Rectangle {
                            id: row
                            required property int index
                            readonly property var file: page.files[index] ?? ({ file: "", added: 0, removed: 0 })
                            objectName: "file" + index
                            x: -12
                            width: facts.each + 12
                            height: 44
                            radius: 11
                            color: hover.hovered ? Qt.alpha(theme.picked, 0.6) : "transparent"
                            border.width: activeFocus ? 2 : 0
                            border.color: theme.focusRing
                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: file.file + ", " + tally.text
                            Accessible.onPressAction: page.showing = index
                            Keys.onReturnPressed: page.showing = index
                            Keys.onSpacePressed: page.showing = index
                            Copy { x: 12; width: tally.x - 24; anchors.verticalCenter: parent.verticalCenter; code: true; elide: Text.ElideMiddle; text: row.file.file }
                            Copy { id: tally; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 12; color: theme.quiet; text: row.file.gone ? "removed" : row.file.unreadable ? "not text" : [row.file.added ? "+" + row.file.added : "", row.file.removed ? "−" + row.file.removed : ""].filter(part => part).join(" ") || "no lines" }
                            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: page.showing = row.index }
                        }
                    }
                }
            }
        }
    }
    Loader {
        id: drawer
        anchors.fill: parent
        active: page.showing >= 0 && page.files.length > 0
        focus: active
        sourceComponent: Changes {
            objectName: "changes"
            focus: true
            files: page.files
            current: page.showing
            askable: page.askable
            busy: page.jobs.busy
            folder: page.job?.folder ?? ""
            onClosed: page.showing = -1
            onWished: words => page.wish(words)
            onEdited: path => { page.touched = true; Qt.openUrlExternally("file://" + encodeURI(path)) }
        }
        onLoaded: (item as Item).forceActiveFocus()
    }
}
