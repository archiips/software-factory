pragma ComponentBehavior: Bound
import QtQuick

Rectangle {
    id: card
    required property var ask
    property bool busy: false
    readonly property var items: ask?.items ?? []
    readonly property bool changed: items.some(item => item.before)
    readonly property bool testing: items.some(item => item.use === "tests")
    readonly property bool starting: items.some(item => item.use === "start")
    readonly property var labels: ({ tests: "Tests", packages: "Packages", start: "Start" })
    readonly property bool shopping: items.some(item => item.use === "packages")
    signal allowed(list<string> texts)
    signal declined
    visible: !!ask
    height: visible ? lines.height + 28 : 0
    radius: 14
    color: theme.attentionTint
    Theme { id: theme }
    Column {
        id: lines
        x: 14
        y: 14
        width: parent.width - 28
        spacing: 8
        Copy { objectName: "permitTitle"; width: parent.width; wrapMode: Text.WordWrap; font.weight: Font.Medium; text: {
                const what = card.testing && card.starting ? "run this project's tests and try it" : card.starting ? "start this project and try it" : card.testing ? "run this project's tests" : "install this project's packages"
                return card.changed ? "Something changed. Still let the app " + what + "?" : "Let the app " + what + "?"
            } }
        Copy { objectName: "permitWhy"; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 13; text: (card.shopping ? "Everything runs in a copy that can't open your other files. Only installing packages uses the internet." : "This runs in a copy, with no internet and no access to your other files.") + " The app asks again if this changes." }
        Repeater {
            model: card.items.reduce((all, item, at) => all.concat(item.before ? [[card.labels[item.use] + ", before", item.before, "permitBefore" + at]] : [], [[card.labels[item.use] + (item.before ? ", now" : ""), item.text, "permitText" + at]]), [])
            Column {
                id: shown
                required property var modelData
                width: lines.width
                spacing: 4
                Copy { font.pixelSize: 13; font.weight: Font.Medium; text: shown.modelData[0] }
                Rectangle {
                    width: parent.width
                    height: Math.min(132, code.height + 16)
                    radius: 10
                    color: theme.panel
                    border.width: view.activeFocus ? 2 : 1
                    border.color: view.activeFocus ? theme.focusRing : theme.line
                    Flickable {
                        id: view
                        x: 10
                        y: 8
                        width: parent.width - 20
                        height: parent.height - 16
                        contentHeight: code.height
                        clip: true
                        activeFocusOnTab: contentHeight > height
                        boundsBehavior: Flickable.StopAtBounds
                        Keys.onDownPressed: flick(0, -400)
                        Keys.onUpPressed: flick(0, 400)
                        Copy { id: code; objectName: shown.modelData[2]; code: true; width: view.width; wrapMode: Text.WrapAnywhere; text: shown.modelData[1].trim() }
                    }
                }
            }
        }
        Row {
            spacing: 8
            Pill { objectName: "permit"; height: 36; primary: true; enabled: !card.busy; text: "Allow and run"; onClicked: card.allowed(card.items.map(item => item.text)) }
            Pill { objectName: "notNow"; height: 36; visible: !card.testing; enabled: !card.busy; text: "Not now"; onClicked: card.declined() }
        }
    }
}
