pragma ComponentBehavior: Bound
import QtQuick

Row {
    id: route
    property int at: 0
    property bool waiting: false
    readonly property var stops: ["Build", "Test", "Review", "Pull request", "Main"]
    Accessible.role: Accessible.StaticText
    Accessible.name: stops[at] + ", step " + (at + 1) + " of " + stops.length
    Theme { id: theme }
    Repeater {
        model: route.stops
        Item {
            id: stop
            required property int index
            required property string modelData
            readonly property bool past: index < route.at
            readonly property bool here: index === route.at
            readonly property int reach: index === 3 ? 84 : 70
            width: index < route.stops.length - 1 ? reach : 30
            height: 36
            Rectangle { visible: stop.index < route.stops.length - 1; x: 7; y: 6; width: stop.reach; height: 2; color: stop.past ? "#35c08b" : theme.line }
            Rectangle {
                width: 14
                height: 14
                radius: 7
                color: stop.past ? "#35c08b" : stop.here ? route.waiting ? "#ffb340" : theme.ink : theme.panel
                border.width: stop.past || stop.here ? 0 : 2
                border.color: theme.line
            }
            Copy { y: 18; text: stop.modelData; font.pixelSize: 11; color: stop.here ? theme.ink : theme.quiet }
        }
    }
}
