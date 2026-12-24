import QtQuick
import QtQuick3D

Node {
    id: station
    required property var modelData
    required property var kit
    required property real time
    required property real yaw
    required property bool motion
    required property int selected
    readonly property bool night: kit.night
    required property vector2d tile
    readonly property int tone: modelData.task.tone
    readonly property int look: modelData.look
    readonly property bool chosen: station.selected === modelData.id
    readonly property vector2d ahead: modelData.ahead
    property real out: tone === 0 ? 1 : 0
    Behavior on out { enabled: station.motion; NumberAnimation { duration: 620; easing.type: Easing.InOutCubic } }
    readonly property vector2d stand: modelData.seat.times(1 - out).plus(modelData.front.times(out))
    x: modelData.x
    z: modelData.z
    Model {
        source: "#Rectangle"
        eulerRotation.x: -90
        y: 0.004
        scale: Qt.vector3d(station.tile.x / 100, station.tile.y / 100, 1)
        castsShadows: false
        depthBias: 100
        materials: CustomMaterial {
            property color fill: station.night ? "#2a2e3a" : "#eff2f7"
            property color rim: station.chosen ? (station.night ? "#8fb0ff" : "#3e6ae1") : station.tone === 0 ? "#f0a13a" : station.night ? "#5a6377" : "#a9b4c6"
            property real sheen: station.night ? 1.12 : 1.02
            property real chosen: station.chosen ? 1 : 0
            property real glow: station.chosen ? 0.15 : 0
            property vector2d tile: station.tile.times(0.5)
            property vector4d corners: Qt.vector4d(...station.modelData.corners)
            property real shade: station.night ? 0.42 : 0.22
            property real depth: station.night ? 0.9 : 0.8
            property vector2d centre: Qt.vector2d(station.x, station.z)
            property vector2d facing: Qt.vector2d(station.ahead.y, -station.ahead.x)
            property vector4d foot: Qt.vector4d(station.stand.x, station.stand.y, 0.62, 0.52)
            property vector4d base: Qt.vector4d(station.ahead.x * 0.62, station.ahead.y * 0.62, 1.35, 0.62)
            sourceBlend: CustomMaterial.SrcAlpha
            destinationBlend: CustomMaterial.OneMinusSrcAlpha
            sourceAlphaBlend: CustomMaterial.One
            destinationAlphaBlend: CustomMaterial.OneMinusSrcAlpha
            vertexShader: "shaders/floor.vert"
            fragmentShader: "shaders/pad.frag"
        }
    }
    component Crew: Node {
        id: crew
        property bool solid: true
        readonly property real time: solid ? station.time : Math.floor(station.time * 10) / 10
        Worker {
            x: station.stand.x
            z: station.stand.y
            eulerRotation.y: (station.modelData.heading * (1 - station.out) * (station.tone === 2 ? 0.45 : 1)) + (station.yaw + Math.sign(station.modelData.heading) * 12) * station.out
            tone: station.tone
            time: crew.time
            seed: station.look
            motion: station.motion
            solid: crew.solid
            kit: station.kit
        }
        Bench {
            x: station.ahead.x * 0.62
            z: station.ahead.y * 0.62
            eulerRotation.y: station.modelData.heading
            look: station.look
            tone: station.tone
            time: crew.time
            kit: station.kit
            solid: crew.solid
        }
    }
    Crew {}
    Crew { solid: false; scale: Qt.vector3d(1, -1, 1) }
}
