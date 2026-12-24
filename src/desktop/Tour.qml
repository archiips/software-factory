pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

FocusScope {
    id: tour
    required property var steps
    property bool motion: !Qt.application.arguments.includes("--reduce-motion")
    property int at: -1
    readonly property bool shown: at >= 0
    readonly property var step: steps[at] ?? null
    readonly property bool last: at === steps.length - 1
    readonly property rect spot: {
        const marks = (step?.marks?.() ?? []).filter(item => item)
        const edges = marks.map(item => { const at = mapFromItem(item.parent, item.x, item.y); return [at.x, at.y, at.x + item.width, at.y + item.height] })
        if (!edges.length || !width || !height)
            return Qt.rect(width / 2, height / 2, 0, 0)
        const left = Math.min(...edges.map(e => e[0])) - 6, top = Math.min(...edges.map(e => e[1])) - 6
        return Qt.rect(left, top, Math.max(...edges.map(e => e[2])) + 6 - left, Math.max(...edges.map(e => e[3])) + 6 - top)
    }
    readonly property bool pointing: spot.width > 0
    signal entered(var step)
    signal finished(string choice)
    function start(): void {
        show(0)
    }
    function show(next: int): void {
        at = Math.max(0, Math.min(steps.length - 1, next))
        entered(step)
        forward.forceActiveFocus()
    }
    function close(choice: string): void {
        at = -1
        finished(choice)
    }
    visible: shown
    Accessible.role: Accessible.Dialog
    Accessible.name: step?.title ?? ""
    Accessible.description: step?.body ?? ""
    Keys.onEscapePressed: close("")
    Keys.onRightPressed: if (!last) show(at + 1)
    Keys.onLeftPressed: if (at > 0) show(at - 1)
    Theme { id: theme }
    MouseArea { anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.AllButtons; onWheel: wheel => wheel.accepted = true }
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"
            fillColor: theme.dark ? "#b0090a0e" : "#8014151b"
            fillRule: ShapePath.OddEvenFill
            PathRectangle { width: tour.width; height: tour.height }
            PathRectangle { x: hole.x; y: hole.y; width: hole.width; height: hole.height; radius: hole.radius }
        }
    }
    Rectangle {
        id: hole
        readonly property bool moves: tour.motion && tour.at > 0 && tour.pointing
        x: tour.spot.x
        y: tour.spot.y
        width: tour.spot.width
        height: tour.spot.height
        radius: Math.min(24, height / 2)
        color: "transparent"
        border.width: tour.pointing ? 3 : 0
        border.color: theme.shells[0]
        Behavior on x { enabled: hole.moves; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
        Behavior on y { enabled: hole.moves; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
        Behavior on width { enabled: hole.moves; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
    }
    Rectangle {
        id: card
        objectName: "tourCard"
        readonly property bool above: tour.spot.y > tour.height / 2
        width: tour.pointing ? 400 : 460
        height: words.height + 48
        x: tour.pointing ? Math.max(24, Math.min(tour.width - width - 24, tour.spot.x + tour.spot.width / 2 - width / 2)) : (tour.width - width) / 2
        y: !tour.pointing ? (tour.height - height) / 2 : above ? tour.spot.y - height - 16 : tour.spot.y + tour.spot.height + 16
        radius: 24
        color: theme.panel
        border.color: theme.line
        Image {
            id: bot
            x: 18
            y: 22
            width: tour.pointing ? 84 : 112
            height: width
            mipmap: true
            source: "art/studio/" + (tour.step?.pose ?? 1) + ".png"
        }
        Column {
            id: words
            x: bot.x + bot.width + 14
            y: 24
            width: parent.width - x - 24
            spacing: 8
            Copy { objectName: "tourTitle"; width: parent.width; title: true; wrapMode: Text.WordWrap; text: tour.step?.title ?? "" }
            Copy { objectName: "tourBody"; width: parent.width; wrapMode: Text.WordWrap; color: theme.quiet; text: tour.step?.body ?? "" }
            Row {
                spacing: 7
                topPadding: 4
                Repeater {
                    model: tour.steps.length
                    Rectangle { required property int index; width: index === tour.at ? 20 : 7; height: 7; radius: 3.5; color: index === tour.at ? theme.ink : theme.line }
                }
            }
            Row {
                spacing: 8
                topPadding: 4
                Pill {
                    id: forward
                    objectName: "tourNext"
                    height: 36
                    focus: true
                    primary: true
                    text: tour.step?.go ?? "Next"
                    KeyNavigation.tab: other
                    KeyNavigation.backtab: other
                    onClicked: tour.last ? tour.close("jobs") : tour.show(tour.at + 1)
                }
                Pill {
                    id: other
                    objectName: "tourSkip"
                    height: 36
                    text: tour.last ? "Look around" : "Skip"
                    KeyNavigation.tab: forward
                    KeyNavigation.backtab: forward
                    onClicked: tour.close(tour.last ? "office" : "")
                }
            }
        }
    }
}
