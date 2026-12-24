import QtQuick
import QtQuick3D
import "../../src/desktop"

Item {
    id: sheet
    property int shot: 0
    width: 840
    height: 840
    View3D {
        id: view
        anchors.fill: parent
        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Transparent
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.VeryHigh
            lightProbe: Texture { source: "../../src/desktop/art/studio/studio.hdr" }
            probeExposure: 0.74
        }
        PerspectiveCamera {
            position: Qt.vector3d(-2.2, 3.4, 13)
            eulerRotation: Qt.vector3d(-7.8, -9.6, 0)
            fieldOfView: 16.5
            clipNear: 1
        }
        DirectionalLight { eulerRotation: Qt.vector3d(-52, -34, 0); brightness: 0.62 }
        Kit { id: finish; night: false }
        Worker {
            visible: sheet.shot < 6
            tone: Math.min(5, sheet.shot)
            desk: 0
            time: 4.95
            seed: 0
            motion: false
            kit: finish
            eulerRotation.y: sheet.shot === 0 ? -4 : 14
        }
        Bench {
            visible: sheet.shot === 6
            look: 1
            tone: 4
            time: 0
            kit: finish
            eulerRotation.y: -18
            scale: Qt.vector3d(1.02, 1.02, 1.02)
        }
    }
}
