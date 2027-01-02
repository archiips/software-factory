pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property var jobs
    readonly property var lessons: jobs.state.lessons?.all ?? []
    readonly property var once: jobs.state.lessons?.once ?? []
    readonly property bool provable: jobs.state.lessons?.provable === true
    readonly property var decisions: jobs.state.decisions ?? []
    property int naming: 0
    property int changing: 0
    signal closed
    signal visited(int job)
    implicitHeight: 460
    Accessible.role: Accessible.Dialog
    Accessible.name: "What the bots remember"
    function standing(lesson: var): string {
        if (lesson.stage === "checked")
            return lesson.caught ? "Checked on every job. Last caught " + new Date(lesson.caught + "T12:00").toLocaleDateString(Qt.locale("en_US"), "d MMMM") + "." : "Checked on every job."
        if (lesson.stage === "making")
            return "A bot is writing a check for it."
        return lesson.faded ? "The files this was about are gone from the project, so you could forget it." : "Every bot is reminded of this."
    }
    Theme { id: theme }
    Column {
        id: top
        width: parent.width
        spacing: 6
        Copy { title: true; font.pixelSize: 26; text: "What the bots remember" }
        Copy { objectName: "about"; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: page.jobs.state.trouble || (page.lessons.length + page.once.length === 0 ? "Chief and every bot follow these." : page.provable ? "A check stops the same mistake for good." : "This project has no tests the app can run, so bots only get reminders.") }
    }
    Flickable {
        id: scroll
        y: top.height + 16
        width: parent.width
        height: choices.y - y - 14
        clip: true
        contentHeight: all.height
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: all
            width: scroll.width
            spacing: 12
            Copy { objectName: "decidedTitle"; visible: page.decisions.length > 0; font.weight: Font.Medium; text: "You decided" }
            Repeater {
                model: page.decisions
                Item {
                    id: choice
                    required property var modelData
                    readonly property bool open: page.changing === modelData.id
                    width: all.width
                    height: open ? about.height + 6 + answer.height : Math.max(about.height, 22)
                    Copy { id: about; objectName: "decision" + choice.modelData.id; width: parent.width - actions.width - 12; wrapMode: Text.WordWrap; font.pixelSize: 14; text: choice.modelData.ask + " " + choice.modelData.answer }
                    Row {
                        id: actions
                        y: -4
                        anchors.right: parent.right
                        spacing: 14
                        visible: !choice.open
                        Link { objectName: "redecide" + choice.modelData.id; enabled: !page.jobs.busy; text: "Change"; Accessible.name: "Change: " + choice.modelData.ask; onClicked: { page.changing = choice.modelData.id; answer.text = choice.modelData.answer; answer.forceActiveFocus(); answer.selectAll() } }
                        Link { objectName: "undecide" + choice.modelData.id; enabled: !page.jobs.busy; text: "Forget"; Accessible.name: "Forget: " + choice.modelData.ask; onClicked: page.jobs.redecide(choice.modelData.id, "") }
                    }
                    Field { id: answer; objectName: "answer" + choice.modelData.id; visible: choice.open; y: about.height + 6; width: parent.width; maximumLength: 120; placeholderText: "Your answer"; Accessible.name: choice.modelData.ask; onAccepted: { page.changing = 0; if (text.trim()) page.jobs.redecide(choice.modelData.id, text) } Keys.onEscapePressed: page.changing = 0 }
                }
            }
            Repeater {
                model: page.lessons
                Rectangle {
                    id: card
                    required property var modelData
                    width: all.width
                    height: inside.height + 28
                    radius: 14
                    color: theme.page
                    Column {
                        id: inside
                        x: 14
                        y: 14
                        width: parent.width - 28
                        spacing: 6
                        Item {
                            visible: !field.visible
                            width: parent.width
                            height: Math.max(name.height, 22)
                            Copy { id: name; objectName: "lesson" + card.modelData.id; width: parent.width - (reword.visible ? reword.width + 12 : 0); wrapMode: Text.WordWrap; font.weight: Font.Medium; text: card.modelData.title }
                            Link { id: reword; objectName: "rename" + card.modelData.id; y: -4; anchors.right: parent.right; visible: card.modelData.stage === "told"; enabled: !page.jobs.busy; text: "Reword"; onClicked: { page.naming = card.modelData.id; field.text = card.modelData.title; field.forceActiveFocus() } }
                        }
                        Field { id: field; objectName: "name" + card.modelData.id; visible: page.naming === card.modelData.id; width: parent.width; maximumLength: 100; placeholderText: "What to remember"; onAccepted: { page.naming = 0; page.jobs.rename(card.modelData.id, text) } Keys.onEscapePressed: page.naming = 0 }
                        Copy { objectName: "standing" + card.modelData.id; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: page.standing(card.modelData) }
                        Repeater {
                            model: card.modelData.stage === "told" ? card.modelData.from : []
                            Item {
                                id: example
                                required property var modelData
                                width: inside.width
                                height: Math.max(words.height, 22)
                                Copy { id: words; width: parent.width - (apart.visible ? apart.width + 12 : 0); wrapMode: Text.WordWrap; font.pixelSize: 13; text: "\u201c" + example.modelData.words + "\u201d" }
                                Link { id: apart; objectName: "split" + example.modelData.id; y: -4; anchors.right: parent.right; visible: card.modelData.from.length > 1; enabled: !page.jobs.busy; text: "Not the same"; onClicked: page.jobs.split(example.modelData.id) }
                            }
                        }
                        Row {
                            topPadding: 4
                            spacing: 8
                            visible: card.modelData.stage !== "checked"
                            Pill { objectName: "train" + card.modelData.id; height: 36; visible: card.modelData.stage === "told" && page.provable; enabled: !page.jobs.busy; primary: card.modelData.faded !== true; text: "Make a check"; onClicked: page.jobs.train(card.modelData.id) }
                            Pill { objectName: "visit" + card.modelData.id; height: 36; visible: card.modelData.stage === "making"; text: "See the job"; onClicked: page.visited(card.modelData.work) }
                            Pill { objectName: "unlearn" + card.modelData.id; height: 36; primary: card.modelData.faded === true; visible: card.modelData.stage === "told"; enabled: !page.jobs.busy; text: "Forget it"; onClicked: page.jobs.unlearn(card.modelData.id) }
                        }
                    }
                }
            }
            Copy { objectName: "onceTitle"; visible: page.once.length > 0; font.weight: Font.Medium; text: page.lessons.length ? "Said once" : "Said so far" }
            Repeater {
                model: page.once
                Item {
                    id: single
                    required property var modelData
                    width: all.width
                    height: Math.max(said.height, 22)
                    Copy { id: said; width: parent.width - keep.width - 12; wrapMode: Text.WordWrap; font.pixelSize: 13; text: single.modelData.words }
                    Link { id: keep; objectName: "mind" + single.modelData.id; y: -4; anchors.right: parent.right; enabled: !page.jobs.busy; text: "Always remember"; onClicked: page.jobs.mind(single.modelData.id) }
                }
            }
        }
    }
    Pill { id: choices; objectName: "done"; anchors.bottom: parent.bottom; focus: true; text: "Close"; onClicked: page.closed() }
}
