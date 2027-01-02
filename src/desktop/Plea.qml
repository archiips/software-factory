import QtQuick

Rectangle {
    id: plea
    property string about: ""
    property bool busy: false
    signal sent(string words)
    signal closed
    width: parent?.width ?? 0
    height: 104
    radius: 16
    color: theme.panel
    border.width: 2
    border.color: theme.focusRing
    Component.onCompleted: words.forceActiveFocus()
    Theme { id: theme }
    Field {
        id: words
        objectName: "pleaWords"
        x: 10
        y: 10
        width: parent.width - 20
        maximumLength: 280
        placeholderText: "What should be different here?"
        Accessible.name: "What should be different about " + plea.about + "?"
        onAccepted: if (text.trim() && !plea.busy) plea.sent(text.trim())
        Keys.onEscapePressed: plea.closed()
    }
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        spacing: 8
        Pill { objectName: "pleaCancel"; height: 36; text: "Cancel"; onClicked: plea.closed() }
        Pill { objectName: "pleaSend"; height: 36; primary: true; enabled: !plea.busy && words.text.trim() !== ""; text: "Ask the builder to change it"; onClicked: plea.sent(words.text.trim()) }
    }
}
