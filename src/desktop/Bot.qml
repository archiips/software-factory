pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: bot
    property color shell: "#58b7ea"
    property bool awake: true
    property bool raised: false
    property bool whole: false
    property bool seated: false
    property bool pad: !seated
    readonly property real u: whole ? height / 130 : height / 72
    implicitWidth: (whole ? 102 : 80) * u
    Theme { id: theme }
    component Part: Rectangle {
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.lighter(bot.shell, 1.16) }
            GradientStop { position: 0.55; color: bot.shell }
            GradientStop { position: 1; color: Qt.darker(bot.shell, 1.14) }
        }
    }
    Item {
        visible: bot.whole
        Rectangle { visible: bot.pad; x: -44 * bot.u; y: 92 * bot.u; width: 190 * bot.u; height: 38 * bot.u; radius: height / 2; color: theme.floor }
        Rectangle { visible: !bot.seated; x: 14 * bot.u; y: 109 * bot.u; width: 74 * bot.u; height: 13 * bot.u; radius: height / 2; color: "#171a20"; opacity: 0.07 }
        Rectangle { visible: !bot.seated; x: 26 * bot.u; y: 111 * bot.u; width: 50 * bot.u; height: 8 * bot.u; radius: height / 2; color: "#171a20"; opacity: 0.12 }
        Part { x: 32 * bot.u; y: 98 * bot.u; width: 16 * bot.u; height: 17 * bot.u; radius: 6 * bot.u }
        Part { x: 54 * bot.u; y: 98 * bot.u; width: 16 * bot.u; height: 17 * bot.u; radius: 6 * bot.u }
        Part { x: 20 * bot.u; y: 74 * bot.u; width: 12 * bot.u; height: 27 * bot.u; radius: width / 2 }
        Part {
            x: 69 * bot.u
            y: (bot.raised ? 36 : 74) * bot.u
            width: 12 * bot.u
            height: (bot.raised ? 48 : 27) * bot.u
            radius: width / 2
            transformOrigin: Item.Bottom
            rotation: bot.raised ? 38 : 0
        }
        Part { x: 29 * bot.u; y: 66 * bot.u; width: 44 * bot.u; height: 39 * bot.u; radius: 15 * bot.u }
    }
    Item {
        x: (bot.whole ? 11 : 0) * bot.u
        Part { x: 55 * bot.u; width: 13 * bot.u; height: 24 * bot.u; radius: 4 * bot.u }
        Part { y: 11 * bot.u; width: 80 * bot.u; height: 60 * bot.u; radius: 23 * bot.u }
        Rectangle {
            x: 9 * bot.u
            y: 24 * bot.u
            width: 62 * bot.u
            height: 34 * bot.u
            radius: 16 * bot.u
            color: "#10151c"
            Repeater {
                model: 2
                Rectangle {
                    required property int index
                    x: (index ? 37 : 17) * bot.u
                    y: 17 * bot.u - height / 2
                    width: 8 * bot.u
                    height: (bot.awake ? 15 : 3) * bot.u
                    radius: width / 2
                    color: bot.awake ? "#a9f3ff" : "#6f8f9c"
                }
            }
        }
    }
}
