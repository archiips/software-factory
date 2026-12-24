pragma ComponentBehavior: Bound
import QtQuick

Rectangle {
    id: screen
    required property int tone
    required property int look
    required property real time
    required property bool night
    readonly property bool lit: tone < 4
    readonly property bool pale: look % 2 === 1 && !night
    readonly property int tick: tone === 1 ? Math.floor(time * 9) : 40 + look * 17
    readonly property color accent: ["#ffb347", "#35c08b", "#7c8cf8", "#f0566a", "#8fa3ba", "#58b7ea"][tone]
    readonly property color text: pale ? "#a3aec2" : "#5d6b86"
    readonly property var inks: pale ? ["#5b7cf0", "#12a57f", "#a3aec2", "#d9822b", "#a65be0"] : ["#82a4ff", "#4fd6b0", "#73819c", "#ffbd70", "#cf9bff"]
    color: !lit ? "#10141c" : pale ? "#f7f9fd" : "#151b28"
    clip: true
    function noise(n: int): real {
        const x = Math.sin(n * 127.1 + look * 311.7) * 43758.5453
        return x - Math.floor(x)
    }
    Item {
        visible: screen.lit
        anchors.fill: parent
        Rectangle { width: parent.width; height: 26; color: screen.pale ? "#e9eef7" : "#1f2737" }
        Rectangle { x: 14; y: 9; width: 8; height: 8; radius: 4; color: screen.accent }
        Rectangle { x: 32; y: 10; width: 74; height: 6; radius: 3; color: screen.text }
        Item {
            id: code
            visible: screen.look % 3 === 0
            readonly property int typed: 17
            readonly property int line: Math.floor(screen.tick / typed)
            readonly property int visibleLines: Math.max(0, Math.floor((screen.height - 46) / 17))
            anchors { fill: parent; topMargin: 38 }
            Repeater {
                model: code.visible ? code.visibleLines : 0
                Row {
                    id: row
                    required property int index
                    readonly property int key: code.line - code.visibleLines + 1 + index
                    readonly property bool writing: index === code.visibleLines - 1
                    readonly property int indent: [0, 1, 1, 2, 2, 3, 2, 1][((key % 8) + 8) % 8]
                    x: 34 + indent * 20
                    y: index * 17
                    width: writing ? (screen.width - 120) * ((screen.tick % code.typed) / code.typed) : screen.width
                    height: 9
                    clip: true
                    spacing: 7
                    Repeater {
                        model: 1 + Math.floor(screen.noise(row.key) * 3.9)
                        Rectangle {
                            required property int index
                            width: 24 + screen.noise(row.key * 5 + index) * 74
                            height: 8
                            radius: 4
                            color: screen.inks[Math.floor(screen.noise(row.key * 3 + index * 7) * 5)]
                        }
                    }
                }
            }
            Rectangle {
                visible: screen.tone === 1 && screen.tick % 6 < 4
                x: 38 + (screen.width - 120) * ((screen.tick % code.typed) / code.typed)
                y: (code.visibleLines - 1) * 17 - 2
                width: 5
                height: 13
                color: screen.accent
            }
        }
        Item {
            visible: screen.look % 3 === 1
            anchors { fill: parent; margins: 16; topMargin: 40 }
            readonly property int built: screen.tone === 1 ? Math.floor(screen.tick / 6) % 14 : 14
            Rectangle { width: parent.width * 0.24; height: parent.height; radius: 8; color: screen.pale ? "#e9eef7" : "#1f2737" }
            Grid {
                id: tiles
                x: parent.width * 0.29
                columns: 3
                spacing: 10
                Repeater {
                    model: 9
                    Rectangle {
                        required property int index
                        width: (screen.width * 0.66 - 32) / 3 - 7
                        height: (screen.height - 82) / 3
                        radius: 8
                        opacity: index < tiles.parent.built ? 1 : 0.16
                        color: screen.pale ? ["#dfe7ff", "#d6f5ea", "#ffe9cf"][index % 3] : ["#2b3a66", "#1d4a45", "#4d3d2c"][index % 3]
                        Rectangle { x: 9; anchors.bottom: parent.bottom; anchors.bottomMargin: 9; width: parent.width * (0.35 + screen.noise(parent.index) * 0.35); height: 6; radius: 3; color: screen.inks[[0, 1, 3][parent.index % 3]] }
                    }
                }
            }
        }
        Item {
            id: checks
            visible: screen.look % 3 === 2
            anchors { fill: parent; margins: 16; topMargin: 40 }
            readonly property int rows: Math.max(0, Math.floor((screen.height - 56) / 24))
            readonly property int passed: screen.tone === 1 ? Math.floor(screen.tick / 7) % (rows + 3) : screen.tone === 3 ? rows - 2 : rows
            Repeater {
                model: checks.visible ? checks.rows : 0
                Item {
                    id: check
                    required property int index
                    readonly property bool broken: screen.tone === 3 && index === checks.passed
                    y: index * 24
                    Rectangle { width: 13; height: 13; radius: 6.5; color: check.broken ? "#f0566a" : check.index < checks.passed ? "#35c08b" : "transparent"; border.width: 2; border.color: check.broken ? "#f0566a" : check.index < checks.passed ? "#35c08b" : screen.text }
                    Rectangle { x: 25; y: 3; width: (screen.width - 75) * (0.3 + screen.noise(check.index) * 0.6); height: 7; radius: 3.5; color: check.broken ? "#f0566a" : screen.text; opacity: check.index <= checks.passed ? 1 : 0.4 }
                }
            }
        }
        Rectangle {
            visible: screen.tone === 0
            anchors.centerIn: parent
            width: Math.min(parent.width - 40, 250)
            height: 96
            radius: 14
            color: screen.pale ? "#ffffff" : "#263047"
            border.width: 3
            border.color: screen.accent
            Rectangle { x: 20; y: 22; width: parent.width * 0.6; height: 8; radius: 4; color: screen.pale ? "#59657c" : "#c9d3e6" }
            Rectangle { x: 20; y: 56; width: 74; height: 22; radius: 11; color: screen.accent }
            Rectangle { x: 104; y: 56; width: 58; height: 22; radius: 11; color: "transparent"; border.width: 2; border.color: screen.text }
        }
    }
}
