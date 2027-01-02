pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property var rules
    property var jobs: null
    property string leaving: ""
    property var told: ({})
    property var running: ({})
    property int current: 2
    property string sheet: ""
    readonly property var state: rules.state
    readonly property var entries: state.rules ?? []
    readonly property var entry: entries[current] ?? null
    readonly property var project: (state.projects ?? []).find(p => p.id === state.project) ?? null
    readonly property bool fresh: (state.revision ?? 0) === 0
    readonly property var blocked: entries.filter(rule => rule.blocked)
    readonly property int active: running[project?.name ?? ""] ?? 0
    readonly property var modes: words.modes
    readonly property var effects: ["Bots ignore this rule.", "Bots are told about this rule before they start. Nobody checks it.", "You get a warning if this isn't met. Work carries on.", "Work isn't done until this is met."]
    readonly property var names: words.rules
    readonly property var meanings: [
        "Clear names and tests explain the code, so comments stay rare.",
        "Bug fixes reproduce the problem, name what was wrong and add a test.",
        "A test you approved passes on this exact change.",
        "Code only depends on the parts it's allowed to use.",
        "Every goal has its own proof. An agent saying it's done doesn't count.",
        "Break the code on purpose and make sure the tests notice.",
        "A proof tool confirms one exact property.",
        "Someone who didn't work on the change agrees with it."
    ]
    readonly property var checks: words.checks
    readonly property var cases: ["Every check passes", "A test fails", "One goal has no proof", "Nobody else reviewed it"]
    readonly property var signs: [
        [],
        ["You tick off every step", "A step doesn't work", "You haven't gone through it yet"],
        ["The tests pass", "A test fails", "The tests haven't run yet"],
        ["Every part stays in its place", "Code uses a part it shouldn't", "Nobody has looked yet"],
        ["Every goal has proof", "A goal isn't met", "A goal has no proof yet"],
        ["The tests catch every mistake", "The tests miss a mistake", "It hasn't been tried yet"],
        ["The proof holds", "The proof fails", "The proof hasn't run yet"],
        ["The bot says it's met", "The bot finds a problem", "The bot isn't sure"]
    ]
    readonly property var helpers: ["", "Steps you write and check yourself", "Uses your project's own tests", "Looks for code using parts it shouldn't", "Makes sure every goal has proof", "Breaks the code to see if tests notice", "Proves one exact property", "A bot that didn't do the work reads it"]
    readonly property var outcomes: {
        const mode = entry?.mode ?? 0, check = entry?.check ?? 0
        if (mode < 2)
            return []
        if (check === 0 || !entry.ready)
            return [mode === 3 ? [0, "It isn't set up yet", "Choose or set up a check below before you save"] : [0, "Nothing can check this yet", "You see a warning every time"]]
        const after = mode === 3 ? ["This rule is met", "Work stops until it's fixed", check === 7 ? "You decide" : "Work waits"] : ["This rule is met", "You see a warning, work carries on", "You see a warning, work carries on"]
        return signs[check].map((sign, i) => [[2, 3, 0][i], sign, after[i]])
    }
    readonly property var shifts: (state.examples ?? []).map((example, i) => {
        const same = example.before.verdict === example.after.verdict
        const say = result => same ? verdict(result) : words.verdicts[result.verdict]
        return { title: cases[i], before: example.before.verdict === undefined ? "" : say(example.before), after: say(example.after), bad: example.after.verdict === 1 }
    }).filter(shift => shift.before !== shift.after)
    function enroll(): void {
        picker.active = true
    }
    function verdict(result: var): string {
        return words.verdict(result?.verdict === undefined ? null : result)
    }
    function move(by: int) {
        current = Math.max(0, Math.min(entries.length - 1, current + by))
    }
    function shift(by: int) {
        if (entry)
            rules.set(current, Math.max(0, Math.min(3, entry.mode + by)))
    }
    function open(name: string) {
        sheet = name
    }
    function close() {
        sheet = ""
        list.forceActiveFocus()
    }
    function submit(reason: string) {
        const before = state.revision
        rules.save(reason)
        if (state.revision > before)
            close()
    }
    Accessible.role: Accessible.Pane
    Accessible.name: "Project rules"
    Theme { id: theme }
    Words { id: words }
    Shortcut {
        sequences: [StandardKey.Save]
        enabled: page.visible && page.sheet === "" && !!page.state.savable
        onActivated: page.open("review")
    }
    Item {
        id: body
        anchors.fill: parent
        enabled: page.sheet === ""
        Copy { x: 40; y: 84; width: actions.x - x - 24; elide: Text.ElideRight; hero: true; text: !page.project ? "Project rules" : page.fresh ? "Set up " + page.project.name + "." : page.project.name + " rules." }
        Copy {
            objectName: "summary"
            x: 41
            y: 136
            width: parent.width - 82
            elide: Text.ElideRight
            font.pixelSize: 16
            color: page.state.trouble ? theme.danger : theme.quiet
            text: page.state.trouble ? page.state.trouble
                : page.told.project === page.state.project ? page.told.saved ? "The report is in your Downloads folder. Read it before you share it." : "The report couldn't be saved in your Downloads folder."
                : page.fresh && page.blocked.length && (page.state.candidates ?? []).length > 1 && page.blocked[0].id === 2 ? "Which command runs your tests? Pick it on the right."
                : page.fresh && page.blocked.length ? "\"" + page.names[page.blocked[0].id] + "\" needs a check before you can save. Until then this project is read-only."
                : page.fresh && page.state.runner ? "Ready to go. Work is tested with " + page.state.runner + ", in a copy."
                : page.fresh ? "Ready to save. Work can be verified once these rules are on."
                : "Version " + page.state.revision + ". New tasks use these rules. Running tasks keep the ones they started with."
        }
        Row {
            id: actions
            anchors.right: parent.right
            anchors.rightMargin: 40
            y: 92
            spacing: 10
            Pill { objectName: "tell"; visible: page.jobs !== null && !!page.project?.folder && !page.state.dirty && !page.fresh; enabled: !page.jobs?.busy; text: "Save a report"; onClicked: page.jobs.tell(page.state.project) }
            Pill { objectName: "leave"; visible: page.jobs !== null && !!page.project?.folder && !page.state.dirty; text: "Remove project"; onClicked: { page.leaving = ""; page.open("leave") } }
            Pill { objectName: "history"; visible: !page.state.dirty && !page.fresh; text: "History"; onClicked: page.open("history") }
            Pill { objectName: "readonly"; visible: page.fresh && !page.state.dirty; enabled: !page.state.readOnly; text: page.state.readOnly ? "Read-only" : "Keep read-only"; onClicked: page.rules.keepReadOnly() }
            Pill { objectName: "discard"; visible: !!page.state.dirty; text: "Discard"; onClicked: { page.rules.discard(); list.forceActiveFocus() } }
            Pill { objectName: "review"; visible: !!page.state.dirty || page.fresh; enabled: !!page.state.savable; primary: true; text: page.fresh ? "Turn on rules" : "Review changes"; onClicked: page.open("review") }
        }
        Flickable {
            id: shelf
            x: 38
            y: 174
            width: parent.width - 78
            height: 40
            contentWidth: chips.width
            contentHeight: height
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            Row {
                id: chips
                y: 3
                spacing: 8
                Repeater {
                    model: (page.state.projects ?? []).length
                    Chip {
                        required property int index
                        readonly property var modelData: page.state.projects?.[index] ?? ({name: "", id: "", dirty: false})
                        objectName: "project " + modelData.name
                        text: modelData.name
                        marked: modelData.dirty
                        checked: modelData.id === page.state.project
                        onClicked: { page.rules.select(modelData.id); list.forceActiveFocus() }
                    }
                }
                Chip { objectName: "add"; toggles: false; text: "+ Add project"; onClicked: page.enroll() }
            }
        }
        Loader {
            id: picker
            active: false
            source: "Picker.qml"
            Connections {
                target: picker.item
                ignoreUnknownSignals: true
                function onChosen(folder: url) { page.rules.add(folder); picker.active = false }
                function onDismissed() { picker.active = false }
            }
        }
        ListView {
            id: list
            objectName: "rules"
            x: 28
            y: 226
            width: Math.round(parent.width * 0.52)
            height: parent.height - y - 92
            model: page.entries.length
            currentIndex: page.current
            keyNavigationEnabled: false
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            focus: true
            activeFocusOnTab: true
            Keys.onUpPressed: page.move(-1)
            Keys.onDownPressed: page.move(1)
            Keys.onLeftPressed: page.shift(-1)
            Keys.onRightPressed: page.shift(1)
            Keys.onPressed: event => {
                if (event.key !== Qt.Key_Backspace && event.key !== Qt.Key_Delete)
                    return
                page.rules.inherit(page.current)
                event.accepted = true
            }
            delegate: Rectangle {
                id: row
                required property int index
                readonly property var modelData: page.entries[index] ?? ({mode: 0, blocked: false, changed: false})
                readonly property bool current: page.current === index
                objectName: "rule" + index
                width: list.width
                height: 62
                radius: 14
                color: current ? theme.panel : over.hovered ? theme.floor : "transparent"
                border.width: current && list.activeFocus ? 2 : 1
                border.color: current ? (list.activeFocus ? theme.focusRing : theme.line) : "transparent"
                Accessible.role: Accessible.ListItem
                Accessible.name: page.names[index] + ", " + page.modes[modelData.mode] + (modelData.blocked ? ", needs a check" : "") + (modelData.changed ? ", changed" : "")
                Accessible.selected: current
                Rectangle { visible: row.modelData.changed; x: 7; anchors.verticalCenter: parent.verticalCenter; width: 7; height: 7; radius: 3.5; color: theme.shells[0] }
                Copy { x: 22; anchors.bottom: parent.verticalCenter; width: badge.x - x - 12; elide: Text.ElideRight; text: page.names[row.index]; font.pixelSize: 15; font.weight: Font.Medium }
                Copy { x: 22; anchors.top: parent.verticalCenter; anchors.topMargin: 2; width: badge.x - x - 12; elide: Text.ElideRight; text: page.meanings[row.index]; font.pixelSize: 13; color: theme.quiet }
                Rectangle {
                    id: badge
                    readonly property int mode: row.modelData.mode
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.max(74, word.implicitWidth + 24)
                    height: 28
                    radius: 14
                    color: row.modelData.blocked ? theme.dangerTint : mode === 3 ? theme.ink : mode === 2 ? theme.attentionTint : mode === 1 ? theme.picked : "transparent"
                    border.width: mode === 0 ? 1 : 0
                    border.color: theme.line
                    Copy { id: word; anchors.centerIn: parent; font.pixelSize: 13; font.weight: Font.Medium; text: row.modelData.blocked ? "Needs a check" : page.modes[badge.mode]; color: row.modelData.blocked ? theme.danger : badge.mode === 3 ? theme.panel : badge.mode === 2 ? theme.attention : badge.mode === 1 ? theme.ink : theme.quiet }
                }
                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: { page.current = row.index; list.forceActiveFocus() } }
            }
        }
        Rectangle {
            id: panel
            anchors.left: list.right
            anchors.leftMargin: 28
            anchors.right: parent.right
            anchors.rightMargin: 40
            y: list.y
            height: list.height
            radius: 22
            color: theme.panel
            border.color: theme.line
            clip: true
            Flickable {
                id: scroll
                objectName: "inspector"
                anchors.fill: parent
                anchors.topMargin: 1
                anchors.bottomMargin: 1
                contentHeight: inside.height + 40
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                ScrollBar.vertical: ScrollBar { topPadding: 18; bottomPadding: 18; rightPadding: 5; policy: scroll.contentHeight > scroll.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }
                Column {
                    id: inside
                    x: 24
                    y: 20
                    width: scroll.width - 48
                    spacing: 10
                    visible: page.entry !== null
                    Copy { width: parent.width; title: true; elide: Text.ElideRight; text: page.names[page.current] }
                    Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: page.meanings[page.current] }
                    Rectangle {
                        width: parent.width
                        height: 42
                        radius: 21
                        color: theme.floor
                        Row {
                            anchors.fill: parent
                            anchors.margins: 3
                            Repeater {
                                model: page.modes
                                AbstractButton {
                                    id: choice
                                    required property int index
                                    required property string modelData
                                    readonly property bool on: page.entry?.mode === index
                                    objectName: "mode" + index
                                    width: parent.width / 4
                                    height: 36
                                    text: modelData
                                    Accessible.role: Accessible.RadioButton
                                    Accessible.checkable: true
                                    Accessible.checked: on
                                    Keys.onReturnPressed: clicked()
                                    onClicked: page.rules.set(page.current, index)
                                    background: Rectangle { radius: 18; color: choice.on ? theme.panel : "transparent"; border.width: choice.visualFocus ? 2 : choice.on ? 1 : 0; border.color: choice.visualFocus ? theme.focusRing : theme.line }
                                    contentItem: Copy { text: choice.text; font.pixelSize: 13; font.weight: choice.on ? Font.DemiBold : Font.Medium; color: choice.on ? theme.ink : theme.quiet; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                                }
                            }
                        }
                    }
                    Copy { objectName: "effect"; width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: page.effects[page.entry?.mode ?? 0] }
                    Outcomes { width: parent.width; bottomPadding: 6 }
                    Column {
                        width: parent.width
                        spacing: 6
                        topPadding: 6
                        visible: (page.entry?.mode ?? 0) >= 2
                        Copy { text: "Who checks?"; font.weight: Font.DemiBold }
                        Repeater {
                            model: (page.entry?.options ?? []).length
                            AbstractButton {
                                id: option
                                required property int index
                                readonly property var modelData: page.entry?.options[index] ?? ({check: 0, ready: false})
                                readonly property bool on: page.entry?.check === modelData.check
                                objectName: "check" + modelData.check
                                width: inside.width
                                height: 54
                                Accessible.role: Accessible.RadioButton
                                Accessible.name: page.checks[modelData.check] + ", " + page.helpers[modelData.check].toLowerCase() + ", " + (modelData.ready ? "ready" : "not set up")
                                Accessible.checkable: true
                                Accessible.checked: on
                                Keys.onReturnPressed: clicked()
                                onClicked: page.rules.check(page.current, modelData.check)
                                background: Rectangle { radius: 12; color: option.on ? theme.picked : option.hovered ? theme.floor : "transparent"; border.width: option.visualFocus ? 2 : 1; border.color: option.visualFocus ? theme.focusRing : theme.line }
                                contentItem: Item {
                                    Rectangle {
                                        x: 14
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: "transparent"
                                        border.width: 2
                                        border.color: option.on ? theme.ink : theme.quiet
                                        Rectangle { visible: option.on; anchors.centerIn: parent; width: 8; height: 8; radius: 4; color: theme.ink }
                                    }
                                    Copy { x: 44; anchors.bottom: parent.verticalCenter; width: ready.x - x - 8; elide: Text.ElideRight; text: page.checks[option.modelData.check]; font.weight: Font.Medium }
                                    Copy { x: 44; anchors.top: parent.verticalCenter; width: ready.x - x - 8; elide: Text.ElideRight; text: page.helpers[option.modelData.check]; font.pixelSize: 13; color: theme.quiet }
                                    Copy { id: ready; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 13; text: option.modelData.ready ? "Ready" : "Not set up"; color: option.on && !option.modelData.ready ? theme.danger : theme.quiet }
                                }
                                HoverHandler { cursorShape: Qt.PointingHandCursor }
                            }
                        }
                        Copy { objectName: "practiceOnly"; width: parent.width; visible: [4, 7].includes(page.entry?.check ?? 0) && !page.project?.practice; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "Only practice jobs get this check so far." }
                        Copy { width: parent.width; visible: [3, 5, 6].includes(page.entry?.check ?? 0) && !page.entry?.ready; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "The app can't run this tool yet. You can use Warn or Guide for now." }
                        Column {
                            width: parent.width
                            spacing: 6
                            visible: page.entry?.check === 2
                            Copy { width: parent.width; visible: !page.project?.sample || !page.state.runner; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: page.state.runner ? "Uses " + page.state.runner + "." : (page.state.candidates ?? []).length ? "Found in this folder. Pick the one that proves a change works. Nothing runs now." : "No test command found in this folder. You can write a checklist instead." }
                            Flow {
                                width: parent.width
                                spacing: 6
                                Repeater {
                                    model: (page.state.candidates ?? []).length
                                    Chip {
                                        required property int index
                                        readonly property string modelData: page.state.candidates?.[index] ?? ""
                                        objectName: "candidate" + index
                                        text: modelData
                                        checked: page.state.runner === modelData
                                        onClicked: page.rules.bind(index)
                                    }
                                }
                            }
                        }
                        Loader {
                            width: parent.width
                            active: page.entry?.check === 1
                            visible: active
                            sourceComponent: Checklist { steps: page.state.steps ?? []; onEdited: steps => page.rules.steps(steps) }
                        }
                    }
                    Copy {
                        objectName: "source"
                        width: parent.width
                        wrapMode: Text.WordWrap
                        font.pixelSize: 13
                        color: reset.hovered || reset.visualFocus ? theme.focusRing : theme.quiet
                        text: page.entry?.inherited ? "This is the usual setting." : "Go back to the usual setting" + (page.entry?.mode === page.entry?.usual ? "" : ", " + page.modes[page.entry?.usual ?? 0])
                        font.underline: !page.entry?.inherited
                        AbstractButton {
                            id: reset
                            objectName: "inherit"
                            anchors.fill: parent
                            visible: !page.entry?.inherited
                            Accessible.name: "Use the default"
                            Keys.onReturnPressed: clicked()
                            onClicked: page.rules.inherit(page.current)
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                        }
                    }
                }
            }
        }
        Copy { x: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; text: page.width < 1000 ? "← → strictness" : "↑ ↓ choose, ← → strictness, ⌫ default"; font.pixelSize: 13; color: theme.quiet }
        Copy { anchors.right: parent.right; anchors.rightMargin: 40; anchors.bottom: parent.bottom; anchors.bottomMargin: 37; width: page.width * 0.25; horizontalAlignment: Text.AlignRight; elide: Text.ElideMiddle; font.pixelSize: 13; color: theme.quiet; text: page.project?.practice ? "Used in Jobs" : page.project?.sample ? "Sample project" : page.project?.folder ?? "" }
    }
    component Outcomes: Column {
        id: outcomes
        spacing: 4
        Repeater {
            model: page.outcomes.length
            Item {
                id: outcome
                required property int index
                readonly property var modelData: page.outcomes[index] ?? [4, "", ""]
                objectName: "outcome" + index
                width: outcomes.width
                height: Math.max(54, told.height + 8)
                Accessible.role: Accessible.StaticText
                Accessible.name: modelData[1] + ". " + modelData[2]
                Image { x: -6; anchors.verticalCenter: parent.verticalCenter; width: 52; height: 52; mipmap: true; source: "art/studio/" + outcome.modelData[0] + ".png" }
                Column {
                    id: told
                    x: 54
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - x
                    Copy { width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: outcome.modelData[1] }
                    Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: outcome.modelData[2] }
                }
            }
        }
    }
    component Examples: Column {
        id: examples
        spacing: 6
        visible: !page.fresh
        Copy { text: page.shifts.length ? "What changes when a bot finishes" : "Finished work is judged the same as before."; font.weight: page.shifts.length ? Font.DemiBold : Font.Normal }
        Repeater {
            model: page.shifts.length
            Item {
                id: example
                required property int index
                readonly property var modelData: page.shifts[index] ?? ({ title: "", before: "", after: "", bad: false })
                objectName: "example" + index
                width: examples.width
                height: change.y + change.height + 4
                Copy { width: parent.width; elide: Text.ElideRight; text: example.modelData.title; font.pixelSize: 13; color: theme.quiet }
                Copy { id: change; objectName: "outcome"; y: 18; width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; color: example.modelData.bad ? theme.danger : theme.ink; text: example.modelData.before + " → " + example.modelData.after }
            }
        }
    }
    Sheet {
        anchors.fill: parent
        shown: page.sheet !== ""
        onDismissed: page.close()
        source: page.sheet === "review" ? review : page.sheet === "history" ? history : page.sheet === "leave" ? leave : null
    }
    Component {
        id: review
        FocusScope {
            id: form
            implicitHeight: Math.min(page.height - 116, details.implicitHeight + 64)
            Accessible.role: Accessible.Dialog
            Accessible.name: "Review changes"
            Flickable {
                width: parent.width
                height: parent.height - 58
                contentHeight: details.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                Column {
                    id: details
                    width: parent.width
                    spacing: 8
                    Copy { width: parent.width; title: true; font.pixelSize: 26; wrapMode: Text.WordWrap; text: page.fresh ? "Turn on rules for " + page.project?.name + "?" : "Save version " + (page.state.revision + 1) + "?" }
                    Repeater {
                        model: page.entries.filter(rule => rule.changed)
                        Copy {
                            required property var modelData
                            width: details.width
                            wrapMode: Text.WordWrap
                            text: page.names[modelData.id] + ": " + page.modes[modelData.was] + " → " + page.modes[modelData.mode] + (modelData.mode === modelData.was ? ", " + page.checks[modelData.check].toLowerCase() : "") + (modelData.weaker ? " (less strict)" : "")
                            font.weight: Font.Medium
                            color: modelData.weaker ? theme.attention : theme.ink
                        }
                    }
                    Copy { visible: !!page.state.swapped; width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; color: theme.attention; text: "The way tests are checked has changed." }
                    Copy {
                        objectName: "affects"
                        width: parent.width
                        wrapMode: Text.WordWrap
                        color: theme.quiet
                        text: "Applies to new tasks in " + page.project?.name + " only." + (page.active ? " " + (page.active === 1 ? "1 running task keeps" : page.active + " running tasks keep") + " the rules they started with." : "")
                    }
                    Copy { objectName: "testedWith"; visible: page.fresh && !!page.state.runner; width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: "Work is tested with " + page.state.runner + "." }
                    Examples { width: parent.width; topPadding: 4 }
                    Copy { visible: !!page.state.conflict; width: parent.width; wrapMode: Text.WordWrap; color: theme.danger; font.weight: Font.Medium; text: "These rules were changed somewhere else while you were editing. Nothing was saved. Compare your changes with the newest version first." }
                    Copy { visible: !!page.state.trouble; width: parent.width; wrapMode: Text.WordWrap; color: theme.danger; text: page.state.trouble ?? "" }
                    Field {
                        id: reason
                        objectName: "reason"
                        focus: true
                        width: parent.width
                        height: 42
                        maximumLength: 400
                        placeholderText: page.state.reasoned ? "Why? Needed because something gets less strict" : "Why? (optional)"
                        onAccepted: if (save.enabled) page.submit(text)
                    }
                }
            }
            Row {
                anchors.bottom: parent.bottom
                spacing: 10
                Pill { id: save; objectName: "save"; visible: !page.state.conflict; primary: true; enabled: !!page.state.savable && (!page.state.reasoned || reason.text.trim() !== ""); text: page.fresh ? "Turn on" : "Save version " + (page.state.revision + 1); onClicked: page.submit(reason.text) }
                Pill { objectName: "catchup"; visible: !!page.state.conflict; primary: true; text: "Compare with newest"; onClicked: page.rules.catchUp() }
                Pill { objectName: "back"; text: "Keep editing"; onClicked: page.close() }
            }
        }
    }
    Connections {
        target: page.jobs
        ignoreUnknownSignals: true
        function onTold(file) {
            page.told = { project: page.state.project, saved: file.toString() !== "" }
            if (page.told.saved)
                Qt.openUrlExternally(file)
        }
    }
    Connections {
        target: page.rules
        function onChanged() {
            if (page.sheet === "leave" && page.leaving !== "" && page.leaving !== page.state.project)
                page.close()
        }
    }
    Component {
        id: leave
        FocusScope {
            implicitHeight: parting.height
            Accessible.role: Accessible.Dialog
            Accessible.name: "Remove project"
            Column {
                id: parting
                width: parent.width
                spacing: 12
                Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: "Remove " + (page.project?.name ?? "") + "?" }
                Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: "Its jobs, rules, lessons and pictures are deleted for good. Your folder and GitHub stay." }
                Copy { objectName: "copies"; visible: !!page.jobs?.state.copied; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: "Copies made before app updates still include it." }
                Copy { objectName: "refused"; visible: text !== ""; width: parent.width; wrapMode: Text.WordWrap; color: theme.attention; text: page.leaving !== "" && !page.jobs.busy ? page.jobs.state.trouble ?? "" : "" }
                Row {
                    topPadding: 6
                    spacing: 10
                    Pill { objectName: "sure"; primary: true; enabled: !page.jobs.busy; text: "Remove for good"; onClicked: { page.leaving = page.state.project; page.jobs.leave(page.state.project) } }
                    Pill { objectName: "stay"; focus: true; text: "Keep it"; onClicked: page.close() }
                }
            }
        }
    }
    Component {
        id: history
        FocusScope {
            implicitHeight: Math.min(page.height - 116, 104 + past.contentHeight)
            Accessible.role: Accessible.Dialog
            Accessible.name: "History"
            Copy { id: top; title: true; font.pixelSize: 26; text: "Every version of these rules" }
            ListView {
                id: past
                objectName: "past"
                y: 46
                width: parent.width
                height: parent.height - y - 54
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: page.state.history ?? []
                delegate: Item {
                    id: version
                    required property int index
                    required property var modelData
                    width: past.width
                    height: Math.max(58, summary.height + 18)
                    Rectangle { width: parent.width; height: 1; color: theme.line; visible: version.index > 0 }
                    Column {
                        id: summary
                        y: 9
                        width: parent.width - 130
                        spacing: 2
                        Copy { text: "Version " + version.modelData.number + (version.index === 0 ? ", in use" : ""); font.weight: Font.DemiBold }
                        Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: (version.modelData.reason || "No reason given") + (version.modelData.created ? ". " + new Date(version.modelData.created.replace(" ", "T") + "Z").toLocaleDateString(Qt.locale(), Locale.ShortFormat) : "") }
                    }
                    Pill {
                        objectName: "restore" + version.modelData.number
                        visible: version.index > 0 && version.modelData.restorable
                        anchors.right: parent.right
                        y: 11
                        height: 34
                        leftPadding: 14
                        rightPadding: 14
                        text: "Bring back"
                        onClicked: { page.rules.restore(version.modelData.number); if (page.state.dirty) page.open("review"); else page.close() }
                    }
                }
            }
            Pill { focus: true; objectName: "done"; anchors.bottom: parent.bottom; text: "Done"; onClicked: page.close() }
        }
    }
}
