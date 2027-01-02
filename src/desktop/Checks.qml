pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Column {
    id: checks
    required property var job
    property bool busy: false
    readonly property var rules: {
        const all = job?.phase === 3 ? job.proof ?? [] : []
        const calm = rule => rule.parts.every(part => part.result === 0 && part.who !== "You")
        if (!open && all.every(rule => rule.parts.every(part => !part.who)))
            return []
        return all.filter(rule => !calm(rule)).concat(all.filter(calm))
    }
    readonly property bool open: job?.ending === 1 && job?.standing !== "checking"
    readonly property var answers: ["Met", "Not met", "Not checked", "Out of date", "Refused", "Didn't finish", "Checking", "No check yet", "Skipped", "Your call"]
    readonly property string glimpse: (job?.tried?.items ?? []).filter(item => item.picture).pop()?.picture ?? ""
    readonly property string puzzled: {
        for (const rule of open ? rules : [])
            if (rule.judged)
                for (let i = 0; i < rule.parts.length; ++i)
                    if (rule.parts[i].result === 9)
                        return rule.rule + "." + i
        return ""
    }
    readonly property var met: rules.filter(rule => rule.result === 0 && (rule.doubted ?? 0) < 3 && rule.parts.every(part => part.result === 0 && part.who !== "You"))
    readonly property var listed: unfolded ? rules : rules.filter(rule => !met.includes(rule))
    property bool unfolded: false
    signal settled(int rule, int part, bool met)
    property string tests: ""
    signal ticked(int step, bool worked)
    signal forbidden
    signal doubted
    function result(value: int, mode: int): string {
        return answers[value] + (mode === 2 && value !== 0 && value !== 6 ? ", warning" : "")
    }
    function place(text: string): string {
        const at = text.lastIndexOf(":")
        return text.slice(0, at) + ", line " + text.slice(at + 1)
    }
    function told(part: var, judged: bool): string {
        if (part.result === 6 || part.result === 7 && !part.note || part.result === 8 || !part.who)
            return ""
        if (part.who === "You")
            return part.over ? "You disagreed with the reviewer." : part.result === 0 ? "You said yes." : part.result === 1 ? "You said no." : ""
        const where = part.places.length ? " " + part.places.map(place).join("; ") + "." : ""
        if (!judged || part.who === "The app")
            return part.result === 1 && !part.note ? "A file is empty, unreadable or half merged." : part.note
        const lead = part.result === 0 ? "The reviewer says yes." : part.result === 1 ? "The reviewer says no." : part.result === 9 ? "The reviewer couldn't tell." : ""
        return [lead, part.note].filter(text => text).join(" ") + where
    }
    spacing: 4
    visible: rules.length > 0
    Theme { id: theme }
    Words { id: words }
    Copy { topPadding: 4; font.weight: Font.Medium; text: "Rules" }
    Repeater {
        model: checks.listed.length
        Rectangle {
            id: rule
            required property int index
            readonly property var entry: checks.listed[index] ?? ({ rule: 0, mode: 3, check: 0, judged: false, result: 2, parts: [] })
            readonly property bool listed: entry.check === 1 || entry.check === 4
            readonly property bool urgent: checks.open && (entry.result === 1 || entry.result === 9)
            objectName: "check" + entry.rule
            width: checks.width
            height: lines.height + 18
            radius: 14
            color: urgent ? entry.mode === 3 && entry.result === 1 ? theme.dangerTint : theme.attentionTint : theme.page
            Column {
                id: lines
                x: 14
                y: 9
                width: parent.width - 28
                spacing: rule.entry.parts.length > 1 ? 8 : 2
                Item {
                    width: parent.width
                    height: title.height
                    Accessible.role: Accessible.StaticText
                    Accessible.name: title.text + ", " + result.text
                    Copy { id: title; objectName: "title" + rule.entry.rule; width: Math.min(implicitWidth, parent.width - result.width - 12); elide: Text.ElideRight; font.weight: Font.Medium; text: words.rules[rule.entry.rule] }
                    Copy { id: result; objectName: "result" + rule.entry.rule; anchors.right: parent.right; font.pixelSize: 13; font.weight: Font.Medium; text: checks.result(rule.entry.result, rule.entry.mode); color: rule.entry.result === 0 || rule.entry.result === 6 ? theme.quiet : rule.entry.mode === 3 && rule.entry.result === 1 ? theme.danger : theme.attention }
                }
                Repeater {
                    model: rule.entry.parts.length
                    Column {
                        id: part
                        required property int index
                        readonly property var entry: rule.entry.parts[index] ?? ({ text: "", expected: "", result: 2, who: "", note: "", places: [], over: "" })
                        readonly property bool answerable: checks.open && (rule.entry.judged || rule.entry.yours === true)
                        readonly property bool undecided: answerable && entry.result !== 0 && entry.result !== 1
                        width: lines.width
                        Copy { objectName: "asks" + rule.entry.rule + "." + part.index; visible: part.undecided && rule.entry.judged && rule.listed; width: parent.width; font.pixelSize: 13; color: theme.quiet; text: "Does the work do this?" }
                        Copy { visible: rule.listed; width: parent.width; wrapMode: Text.WordWrap; text: part.entry.text }
                        Image { objectName: "glimpse"; visible: checks.glimpse !== "" && checks.puzzled === rule.entry.rule + "." + part.index; width: Math.min(260, parent.width); height: visible ? 150 : 0; asynchronous: true; mipmap: true; fillMode: Image.PreserveAspectFit; horizontalAlignment: Image.AlignLeft; sourceSize.width: 640; source: visible ? "file://" + encodeURI(checks.glimpse) : ""; Accessible.role: Accessible.Graphic; Accessible.name: "The newest picture of this work" }
                        Copy { visible: part.entry.expected !== ""; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: "You should see: " + part.entry.expected }
                        Flow {
                            width: parent.width
                            spacing: 8
                            Copy { id: said; objectName: "said" + rule.entry.rule + "." + part.index; visible: text !== ""; topPadding: 4; width: Math.min(implicitWidth, parent.width); wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: checks.told(part.entry, rule.entry.judged) }
                            Link { objectName: "disagree" + rule.entry.rule + "." + part.index; visible: part.answerable && !part.undecided; enabled: !checks.busy; text: part.entry.who === "You" ? "Change my answer" : "I disagree"; onClicked: checks.settled(rule.entry.rule, part.index, part.entry.result === 1) }
                        }
                        Flow {
                            width: parent.width
                            spacing: 14
                            Link { id: more; property bool shown: false; objectName: "output" + part.index; visible: rule.entry.check === 2 && part.entry.places.length > 0; text: shown ? "Hide what happened" : "Show what happened"; onClicked: shown = !shown }
                            Link { objectName: "forbid"; visible: rule.entry.check === 2 && checks.tests !== "" && !!checks.job?.maker; enabled: !checks.busy; text: "Stop running tests"; onClicked: checks.forbidden() }
                        }
                        Copy { objectName: "printed" + part.index; visible: more.visible && more.shown; width: parent.width; code: true; wrapMode: Text.WrapAnywhere; text: part.entry.places.join("\n") }
                        Row {
                            visible: part.undecided || (checks.open && rule.entry.check === 1)
                            topPadding: 6
                            bottomPadding: 4
                            spacing: 8
                            Chip { objectName: "yes" + rule.entry.rule + "." + part.index; height: 30; filled: true; enabled: !checks.busy; checked: part.entry.result === 0; text: rule.entry.check === 1 ? "I saw that" : "Yes"; onClicked: rule.entry.check === 1 ? checks.ticked(part.index, true) : checks.settled(rule.entry.rule, part.index, true) }
                            Chip { objectName: "no" + rule.entry.rule + "." + part.index; height: 30; filled: true; enabled: !checks.busy; checked: part.entry.result === 1; text: rule.entry.check === 1 ? "I didn't" : "No"; onClicked: rule.entry.check === 1 ? checks.ticked(part.index, false) : checks.settled(rule.entry.rule, part.index, false) }
                        }
                    }
                }
                Flow {
                    visible: (rule.entry.doubted ?? 0) >= 3
                    width: parent.width
                    spacing: 8
                    Copy { objectName: "doubt" + rule.entry.rule; topPadding: 4; width: Math.min(implicitWidth, parent.width); wrapMode: Text.WordWrap; font.pixelSize: 13; text: "You've disagreed with this rule in " + rule.entry.doubted + " jobs." }
                    Link { objectName: "rethink" + rule.entry.rule; text: "Change the rule"; onClicked: checks.doubted() }
                }
            }
        }
    }
    Link { objectName: "metRules"; visible: checks.met.length > 0; text: checks.unfolded ? "Hide the met ones" : checks.met.length === checks.rules.length && checks.met.length > 1 ? "All " + checks.met.length + " met" : checks.met.length + " met"; onClicked: checks.unfolded = !checks.unfolded }
    Copy {
        objectName: "honest"
        visible: (checks.unfolded || !checks.job?.maker) && checks.rules.some(entry => entry.judged)
        width: parent.width
        topPadding: 2
        wrapMode: Text.WordWrap
        font.pixelSize: 13
        color: theme.quiet
        text: checks.job?.maker ? (checks.job.apart ? checks.job.maker + " did the work and " + checks.job.critic + (checks.job.standing === "checking" ? " is checking it" : " checked it") + ". The reviewer" : "The reviewer is another " + checks.job.maker + " bot, so it's the same provider. It") + " reads the change but doesn't run it." : "Pretend bots, so this proves nothing."
    }
}
