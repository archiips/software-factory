pragma ComponentBehavior: Bound
import QtQuick
import QtQuick3D

Node {
    id: bench
    required property int look
    required property int tone
    required property real time
    required property var kit
    property bool solid: true
    readonly property int kind: look % 3
    readonly property var layout: [["wide"], ["flat", "tall"], ["flat"], ["flat", "flat"]][look % 4]
    component Prop: Model {
        required property string part
        source: "art/studio/" + part + ".mesh"
        castsShadows: bench.solid
        receivesShadows: bench.solid
    }
    Prop { part: ["loop", "fin", "stem"][bench.kind]; materials: bench.kind === 0 ? [bench.kit.graphite] : bench.kind === 1 ? [bench.kit.white] : [bench.kit.white, bench.kit.oak] }
    Prop { part: "keys"; y: 1.2; z: -0.33; eulerRotation.y: 180; materials: bench.kind === 0 ? [bench.kit.rubber, bench.kit.graphite] : [bench.kit.white, bench.kit.white] }
    Prop { part: "mouse"; y: 1.2; x: -0.64; z: -0.3; materials: bench.kind === 0 ? bench.kit.graphite : bench.kit.white }
    Prop { part: "mug"; visible: bench.look % 5 < 3; y: 1.2; x: 0.92; z: -0.12; materials: bench.kind === 0 ? bench.kit.white : bench.kit.paints[(bench.look + 2) % 4] }
    component Display: Node {
        required property int index
        required property string modelData
        property Material face: bench.kit.rubber
        readonly property real slot: bench.layout.length === 1 ? 0 : index - 0.5
        x: -slot * (modelData === "tall" ? 1.22 : 1.5)
        y: 1.2 + (modelData === "wide" ? 0.81 : modelData === "flat" ? 0.78 : 0.97)
        z: 0.34 - Math.abs(slot) * 0.16
        eulerRotation.y: slot * 34
        Prop {
            part: parent.modelData
            materials: [bench.kind === 0 ? bench.kit.graphite : bench.kit.white, bench.kit.rubber, parent.face]
        }
    }
    Component {
        id: dull
        Display {}
    }
    Component {
        id: live
        Display {
            id: display
            readonly property size area: ({wide: Qt.size(640, 272), flat: Qt.size(448, 290), tall: Qt.size(288, 468)})[modelData]
            face: PrincipledMaterial {
                lighting: PrincipledMaterial.NoLighting
                baseColorMap: Texture {
                    generateMipmaps: true
                    mipFilter: Texture.Linear
                    sourceItem: Glass {
                        width: display.area.width
                        height: display.area.height
                        tone: bench.tone
                        look: bench.look + display.index
                        time: bench.time
                        night: bench.kit.night
                    }
                }
            }
        }
    }
    Repeater3D {
        model: bench.layout
        delegate: bench.solid ? live : dull
    }
}
