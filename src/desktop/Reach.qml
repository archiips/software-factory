pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: page
    required property string project
    property bool repo: false
    property bool settled: false
    property int reach: 0
    property int picked: settled ? reach : 2
    signal chosen(int reach)
    signal closed
    implicitHeight: body.height
    Accessible.role: Accessible.Dialog
    Accessible.name: "How much bots do by themselves in " + project
    readonly property var modes: [
        { name: "Ask me", about: "You OK every step." },
        { name: "Run checks", about: "Tests without asking." },
        { name: "Hands-off", about: repo ? "Does it all. You merge." : "Does it all. You add it at the end." },
        { name: "Full auto", about: repo ? "Merges safe work too, once you've merged five." : "Merges safe work too. Needs GitHub." }
    ]
    function step(by: int): void {
        picked = Math.max(0, Math.min(modes.length - 1, picked + by))
        cards.itemAt(picked).forceActiveFocus()
    }
    Keys.onUpPressed: step(-1)
    Keys.onDownPressed: step(1)
    Theme { id: theme }
    Column {
        id: body
        width: parent.width
        spacing: 8
        Copy { title: true; font.pixelSize: 26; width: parent.width; wrapMode: Text.WordWrap; text: "How much can bots do alone?" }
        Repeater {
            id: cards
            model: page.modes
            AbstractButton {
                id: card
                required property int index
                required property var modelData
                objectName: "reach" + index
                width: body.width
                height: words.height + 20
                padding: 0
                focus: index === page.picked
                checked: index === page.picked
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.name + (index === 2 ? ", suggested" : "") + ". " + modelData.about
                Accessible.checkable: true
                Accessible.checked: checked
                Keys.onReturnPressed: page.chosen(index)
                onClicked: page.picked = index
                background: Rectangle { radius: 16; color: card.checked ? theme.picked : card.hovered ? theme.floor : "transparent"; border.width: card.visualFocus ? 2 : 1; border.color: card.visualFocus ? theme.focusRing : card.checked ? theme.ink : theme.line }
                contentItem: Item {
                    Rectangle {
                        x: 16
                        anchors.verticalCenter: parent.verticalCenter
                        width: 20
                        height: 20
                        radius: 10
                        color: "transparent"
                        border.width: 2
                        border.color: card.checked ? theme.ink : theme.quiet
                        Rectangle { anchors.centerIn: parent; visible: card.checked; width: 10; height: 10; radius: 5; color: theme.ink }
                    }
                    Column {
                        id: words
                        x: 50
                        y: 10
                        width: parent.width - 66
                        spacing: 2
                        Row {
                            spacing: 10
                            Copy { font.weight: Font.Medium; text: card.modelData.name }
                            Copy { visible: card.index === 2; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 13; color: theme.attention; text: "Suggested" }
                        }
                        Copy { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; color: theme.quiet; text: card.modelData.about }
                    }
                }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
        Copy { width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: "Passwords and keys always come to you." }
        Row {
            topPadding: 6
            spacing: 10
            Pill { objectName: "reached"; primary: true; text: page.settled && page.picked === page.reach ? "Keep " + page.modes[page.picked].name : "Use " + page.modes[page.picked].name; onClicked: page.chosen(page.picked) }
            Pill { objectName: "unreached"; visible: page.settled; text: "Cancel"; onClicked: page.closed() }
        }
    }
}
