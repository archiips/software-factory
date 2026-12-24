pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: form
    required property var people
    property var job: ({})
    property bool ready: false
    readonly property bool complete: name.text.trim() !== "" && files.text.trim() !== ""
    property string owner: ""
    property bool bug: false
    signal edited(var job)
    signal submitted
    function read(): var {
        const list = (text, gap) => text.split(gap).map(part => part.trim()).filter(part => part)
        return { title: name.text, goal: goal.text, owner: owner, paths: list(files.text, ","), expects: list(expects.text, "\n"), bug: bug }
    }
    function changed(): void {
        if (ready)
            edited(read())
    }
    function start(): void {
        name.forceActiveFocus()
    }
    spacing: 8
    Component.onCompleted: {
        name.text = job.title ?? ""
        goal.text = job.goal ?? ""
        files.text = (job.paths ?? []).join(", ")
        expects.text = (job.expects ?? []).join("\n")
        owner = job.owner ?? people[0]
        bug = job.bug ?? false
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
        label: "Agent"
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
        label: "Goal"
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
