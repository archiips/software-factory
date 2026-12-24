pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: form
    required property var people
    property var job: ({})
    property var models: []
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
        return { title: name.text, goal: goal.text, owner: owner, paths: list(files.text, ","), expects: list(expects.text, "\n"), bug: bug, model: engine, effort: effort, why: engine === (job.model ?? "") && effort === (job.effort ?? "") ? job.why ?? "" : "" }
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
        effort = job.effort ?? ""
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
    Line {
        visible: form.models.length > 0
        label: "Model"
        Column {
            width: parent.width
            topPadding: 8
            spacing: 6
            Copy { objectName: "engine"; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; text: (form.picked ? form.picked.name + (form.effort ? ", " + form.effort + " thinking" : "") : "The usual one") + (form.job.why && form.engine === form.job.model ? ". " + form.job.why : "") }
            Link { objectName: "tune"; visible: !form.tuning; text: "Change"; onClicked: form.tuning = true }
            Flow {
                visible: form.tuning
                width: parent.width
                spacing: 8
                Repeater {
                    model: form.models
                    Chip { required property var modelData; objectName: "model" + modelData.id; text: modelData.name; checked: form.engine === modelData.id; onClicked: { form.engine = modelData.id; if (!modelData.efforts.includes(form.effort)) form.effort = modelData.efforts[0]; form.changed() } }
                }
            }
            Flow {
                visible: form.tuning && form.picked !== null
                width: parent.width
                spacing: 8
                Repeater {
                    model: form.picked?.efforts ?? []
                    Chip { required property string modelData; objectName: "effort" + modelData; text: modelData; checked: form.effort === modelData; onClicked: { form.effort = modelData; form.changed() } }
                }
            }
        }
    }
}
