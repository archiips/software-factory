pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: desk
    property int tone: 4
    property color shell: "#58b7ea"
    readonly property real u: height / 124
    implicitWidth: 168 * u
    Theme { id: theme }
    Rectangle { visible: desk.tone === 0; x: 4 * desk.u; y: 80 * desk.u; width: 160 * desk.u; height: 46 * desk.u; radius: height / 2; color: theme.attentionTint }
    Rectangle { x: 14 * desk.u; y: 108 * desk.u; width: 140 * desk.u; height: 16 * desk.u; radius: height / 2; color: theme.ink; opacity: 0.08 }
    Bot {
        objectName: "bot"
        x: 50 * desk.u
        y: (desk.tone === 0 ? 0 : 12) * desk.u
        height: 112 * desk.u
        whole: true
        seated: true
        shell: desk.shell
        awake: desk.tone < 2
        raised: desk.tone === 0
        layer.enabled: desk.tone === 5
        opacity: desk.tone === 5 ? 0.45 : 1
    }
    Rectangle { x: 26 * desk.u; y: 74 * desk.u; width: 8 * desk.u; height: 14 * desk.u; color: "#aeb8c5" }
    Rectangle {
        x: 8 * desk.u
        y: 46 * desk.u
        width: 44 * desk.u
        height: 32 * desk.u
        radius: 6 * desk.u
        color: desk.tone < 2 ? "#10151c" : "#c3ccd7"
        Column {
            visible: desk.tone === 1
            x: 8 * desk.u
            y: 8 * desk.u
            spacing: 4 * desk.u
            Repeater {
                model: [26, 16, 21]
                Rectangle {
                    required property int modelData
                    width: modelData * desk.u
                    height: 3 * desk.u
                    radius: height / 2
                    color: "#a9f3ff"
                }
            }
        }
        Rectangle { visible: desk.tone === 0; anchors.centerIn: parent; width: 10 * desk.u; height: width; radius: width / 2; color: "#ffb340" }
    }
    Rectangle { x: 18 * desk.u; y: 94 * desk.u; width: 9 * desk.u; height: 24 * desk.u; radius: 3 * desk.u; color: "#c3ccd7" }
    Rectangle { x: 141 * desk.u; y: 94 * desk.u; width: 9 * desk.u; height: 24 * desk.u; radius: 3 * desk.u; color: "#c3ccd7" }
    Rectangle { x: 6 * desk.u; y: 86 * desk.u; width: 156 * desk.u; height: 15 * desk.u; radius: 7 * desk.u; color: "#cfd7e1" }
    Rectangle { x: 6 * desk.u; y: 84 * desk.u; width: 156 * desk.u; height: 11 * desk.u; radius: height / 2; color: theme.panel }
}
