import QtQuick
import QtQuick3D

Node {
    id: worker
    required property int tone
    required property real time
    required property real seed
    required property bool motion
    required property var kit
    readonly property Material paint: kit.paints[tone]
    readonly property Material dark: kit.rubber
    readonly property Material glass: kit.glass
    readonly property Material glow: kit.glows[tone]
    property bool solid: true
    property real desk: tone === 1 ? 1 : tone === 0 ? 0 : 0.0
    property real hail: tone === 0 ? 1 : 0
    property real slump: [0, 0, 0, 1, 0.85, 0.55][tone]
    property real open: [1, 1, 1, 0.55, 0.1, 0.1][tone]
    Behavior on desk { enabled: worker.motion; NumberAnimation { duration: 620; easing.type: Easing.InOutCubic } }
    Behavior on hail { enabled: worker.motion; NumberAnimation { duration: 620; easing.type: Easing.InOutCubic } }
    Behavior on slump { enabled: worker.motion; NumberAnimation { duration: 900; easing.type: Easing.InOutCubic } }
    Behavior on open { enabled: worker.motion; NumberAnimation { duration: 260 } }
    readonly property real t: time + seed * 7.31
    readonly property real typing: desk * smooth(-0.55, 0.05, Math.sin(t * 0.83) + 0.55 * Math.sin(t * 1.9 + seed))
    readonly property real blink: {
        const beat = t % 4.7
        return beat < 0.16 ? Math.abs(beat - 0.08) / 0.08 : 1
    }
    readonly property real wave: hail * smooth(0.25, 0.6, Math.sin(t * 1.15 + 1.2))
    readonly property real upperLength: 0.4
    readonly property real lowerLength: 0.4
    function smooth(low: real, high: real, value: real): real {
        const x = Math.max(0, Math.min(1, (value - low) / (high - low)))
        return x * x * (3 - 2 * x)
    }
    function mix(a: real, b: real, amount: real): real {
        return a + (b - a) * amount
    }
    function reach(side: int): var {
        const tap = Math.max(0, Math.sin(t * 12.4 + side * 1.55 + Math.sin(t * 3.1)))
        const rise = -0.06 + typing * tap * 0.05
        const ahead = 0.62 + typing * 0.03 * Math.sin(t * 2.3 + side)
        const across = 0.27 + typing * 0.05 * Math.sin(t * 1.7 + side * 2)
        const flat = Math.hypot(ahead, across)
        const span = Math.min(upperLength + lowerLength - 0.002, Math.hypot(flat, rise))
        const aim = Math.atan2(flat, -rise)
        const inner = Math.acos((upperLength ** 2 + span ** 2 - lowerLength ** 2) / (2 * upperLength * span))
        const bend = Math.PI - Math.acos((upperLength ** 2 + lowerLength ** 2 - span ** 2) / (2 * upperLength * lowerLength))
        const degrees = 180 / Math.PI
        return {turn: Math.atan2(across, ahead) * degrees, lift: (aim - inner) * degrees, bend: bend * degrees, wrist: 78 - tap * typing * 9 - (aim - inner + bend) * degrees}
    }
    component Shape: Model {
        required property string part
        source: "art/studio/" + part + ".mesh"
        castsShadows: worker.solid
        receivesShadows: worker.solid
    }
    component Arm: Node {
        id: arm
        required property int side
        readonly property real raised: side < 0 ? worker.hail : 0
        readonly property var pose: worker.reach(side)
        readonly property real swing: raised * worker.wave * 17 * Math.sin(worker.t * 7.6)
        x: side * 0.5
        y: 0.25
        eulerRotation: Qt.vector3d(
            -worker.mix(worker.mix(6, -4, worker.slump), pose.lift, worker.desk) * (1 - raised) - raised * 8,
            -side * pose.turn * worker.desk,
            side * worker.mix(worker.mix(15, 9, worker.slump) * (1 - worker.desk), 96 + worker.wave * 8, raised))
        Shape { part: "upper"; materials: worker.paint }
        Node {
            y: -worker.upperLength
            eulerRotation: Qt.vector3d(
                -worker.mix(worker.mix(24, 6, worker.slump), arm.pose.bend, worker.desk) * (1 - arm.raised),
                0,
                arm.side * arm.raised * worker.mix(38, 34, worker.wave) + arm.swing)
            Shape { part: "lower"; materials: worker.paint }
            Shape {
                part: arm.side < 0 ? "palm" : "hand"
                y: -worker.lowerLength
                eulerRotation: Qt.vector3d(-arm.pose.wrist * worker.desk, 0, arm.swing * 0.4)
                materials: worker.paint
            }
        }
    }
    Shape { part: "legs"; materials: [worker.paint, worker.dark] }
    Node {
        y: 1.14 - worker.slump * 0.035 + (worker.desk + worker.hail) * 0.012 * Math.sin(worker.t * 1.9)
        eulerRotation: Qt.vector3d(worker.slump * 5 + worker.desk * 3.5, 0, worker.typing * 0.7 * Math.sin(worker.t * 2.1))
        Shape { part: "torso"; materials: [worker.paint, worker.dark, worker.glow] }
        Arm { side: -1 }
        Arm { side: 1 }
        Node {
            y: 0.56
            eulerRotation: Qt.vector3d(
                worker.slump * 17 + worker.desk * (5 + 7 * worker.smooth(-0.2, 0.5, Math.sin(worker.t * 0.9 + 2))) - worker.hail * 5,
                worker.desk * 9 * worker.smooth(0.1, 0.6, Math.sin(worker.t * 0.47)) - worker.desk * 7 * worker.smooth(0.3, 0.8, Math.sin(worker.t * 0.61 + 2.4)),
                worker.hail * 5 * Math.sin(worker.t * 1.15) + (worker.tone === 2 ? 4 : 0))
            Node {
                y: 0.58
                Shape { part: "head"; materials: [worker.paint, worker.dark, worker.glass] }
                Repeater3D {
                    model: [-1, 1]
                    Shape {
                        required property int modelData
                        part: worker.tone === 2 ? "smile" : "eye"
                        castsShadows: false
                        x: modelData * 0.3
                        y: -0.05
                        z: 0.749
                        scale: Qt.vector3d(1 + (1 - worker.open) * 0.35, Math.max(0.06, worker.open * (worker.tone < 2 && worker.motion ? worker.blink : 1)), 1)
                        materials: worker.glow
                    }
                }
            }
        }
    }
}
