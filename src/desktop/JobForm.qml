pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: form
    required property var people
    property var job: ({})
    property var models: []
    property var hands: []
    property string hand: ""
    readonly property string maker: (hands.find(one => one.id === hand) ?? hands[0])?.name ?? ""
    readonly property var offered: hands.length > 1 ? models.filter(model => model.maker === (hand || hands[0].id)) : models
    property string engine: ""
    property string effort: ""
    property bool tuning: false
    readonly property var picked: models.find(model => model.id === engine) ?? null
    property bool ready: false
    readonly property bool complete: name.text.trim() !== "" && files.text.trim() !== ""
    property string owner: ""
    property bool bug: false
    signal edited(var job)
    signal submitted
    function read(): var {
        const list = (text, gap) => text.split(gap).map(part => part.trim()).filter(part => part)
        return { title: name.text, goal: goal.text, owner: owner, paths: list(files.text, ","), expects: list(expects.text, "\n"), bug: bug, maker: hand, model: engine, effort: effort, why: engine === (job.model ?? "") && effort === (job.effort ?? "") ? job.why ?? "" : "" }
    }
    function pick(model: var): void {
        engine = model.id
        hand = model.maker ?? ""
        if (!model.efforts.includes(effort))
            effort = model.efforts.includes("medium") ? "medium" : model.efforts[0]
        changed()
    }
    function level(effort: string): string {
        return effort === "xhigh" ? "Extra high" : effort.charAt(0).toUpperCase() + effort.slice(1)
    }
    function changed(): void {
        if (ready)
            edited(read())
    }
    spacing: 8
    Component.onCompleted: {
        name.text = job.title ?? ""
        goal.text = job.goal ?? ""
        files.text = (job.paths ?? []).join(", ")
        expects.text = (job.expects ?? []).join("\n")
        owner = job.owner ?? people[0]
        bug = job.bug ?? false
        engine = job.model ?? ""
        hand = picked?.maker ?? job.maker ?? ""
        effort = job.effort ?? ""
        name.cursorPosition = 0
        files.cursorPosition = 0
        goal.rewind()
        expects.rewind()
        ready = true
    }
    Theme { id: theme }
    component Line: Item {
        id: line
        required property string label
        default property alias inside: slot.data
        width: form.width
        height: slot.height
        Copy { width: 76; y: 8; font.pixelSize: 13; color: theme.quiet; text: line.label }
        Item { id: slot; x: 80; width: parent.width - x; height: childrenRect.height }
    }
    Line {
        label: "Name"
        Field { id: name; objectName: "name"; width: parent.width; focus: true; maximumLength: 80; placeholderText: "Write the opening hours"; Accessible.name: "Name"; onTextEdited: form.changed(); onAccepted: form.submitted() }
    }
    Line {
        label: "Who"
        Row {
            spacing: 8
            Repeater {
                model: form.people
                Chip { required property string modelData; objectName: "agent" + modelData; text: modelData; checked: form.owner === modelData; onClicked: { form.owner = modelData; form.changed() } }
            }
            Item { width: 6; height: 1 }
            Chip { objectName: "bug"; text: "Fixes a bug"; checked: form.bug; onClicked: { form.bug = !form.bug; form.changed() } }
        }
    }
    Line {
        visible: form.models.length > 0
        label: "Model"
        Column {
            width: parent.width
            topPadding: form.tuning && form.picked !== null ? 0 : 8
            spacing: 6
            Copy { objectName: "engine"; visible: !form.tuning || form.picked === null; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; text: form.picked ? form.picked.name + (form.hands.length > 1 ? " from " + form.maker : "") : "Not picked, so " + form.maker + " uses its default" }
            Copy { objectName: "why"; visible: !form.tuning && text !== "" && form.engine === form.job.model && form.effort === form.job.effort; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: form.job.why ?? "" }
            Flow {
                visible: form.tuning && form.hands.length > 1
                width: parent.width
                spacing: 8
                Repeater {
                    model: form.hands
                    Chip { required property var modelData; objectName: "hand" + modelData.id; enabled: form.models.some(model => model.maker === modelData.id); opacity: enabled ? 1 : 0.4; text: modelData.name; checked: form.maker === modelData.name; onClicked: form.pick(form.models.find(model => model.maker === modelData.id)) }
                }
            }
            Flow {
                visible: form.tuning
                width: parent.width
                spacing: 8
                Repeater {
                    model: form.offered
                    Chip { required property var modelData; objectName: "model" + modelData.id; text: modelData.name; checked: form.engine === modelData.id; onClicked: form.pick(modelData) }
                }
            }
        }
    }
    Line {
        visible: form.models.length > 0 && (form.picked !== null || !form.tuning)
        label: "Thinking"
        Column {
            width: parent.width
            topPadding: form.tuning ? 0 : 4
            spacing: 6
            Row {
                visible: !form.tuning
                spacing: 14
                Copy { objectName: "effort"; topPadding: 4; font.pixelSize: 13; text: form.effort ? form.level(form.effort) : form.maker + "'s default" }
                Link { objectName: "tune"; text: "Change"; Accessible.name: "Change model or thinking"; onClicked: form.tuning = true }
            }
            Flow {
                visible: form.tuning
                width: parent.width
                spacing: 8
                Repeater {
                    model: form.picked?.efforts ?? []
                    Chip { required property string modelData; objectName: "effort" + modelData; text: form.level(modelData); checked: form.effort === modelData; onClicked: { form.effort = modelData; form.changed() } }
                }
            }
        }
    }
    Line {
        label: "Task"
        Lines { id: goal; objectName: "goal"; width: parent.width; placeholderText: "What should the bot do?"; onEdited: form.changed(); onSubmitted: form.submitted() }
    }
    Line {
        label: "Files"
        Field { id: files; objectName: "files"; width: parent.width; placeholderText: "The only files it may change, like hours.md"; Accessible.name: "Files"; onTextEdited: form.changed(); onAccepted: form.submitted() }
    }
    Line {
        label: "Done when"
        Lines { id: expects; objectName: "expects"; width: parent.width; placeholderText: "One thing per line. Each gets checked."; onEdited: form.changed(); onSubmitted: form.submitted() }
    }
}
