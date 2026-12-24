pragma ComponentBehavior: Bound
import QtQuick
import QtQuick3D

View3D {
    id: studio
    required property var rig
    required property var stations
    required property int selected
    required property bool motion
    required property bool night
    required property vector2d tile
    property real time: 0
    readonly property bool lively: motion && visible && stations.some(s => s.task.tone < 2)
    FrameAnimation {
        running: studio.lively
        property real pending: 0
        onTriggered: {
            pending += Math.min(0.05, frameTime)
            if (pending < 0.03)
                return
            studio.time += pending
            pending = 0
        }
    }
    environment: SceneEnvironment {
        backgroundMode: SceneEnvironment.Color
        clearColor: studio.haze
        antialiasingMode: SceneEnvironment.MSAA
        antialiasingQuality: SceneEnvironment.High
        tonemapMode: SceneEnvironment.TonemapModeLinear
        lightProbe: Texture { source: "art/studio/studio.hdr" }
        probeExposure: studio.night ? 0.42 : 0.74
        aoEnabled: true
        aoStrength: 45
        aoDistance: 1.2
        aoSoftness: 40
        aoSampleRate: 4
    }
    readonly property color haze: night ? "#1a1c24" : "#fbfbfa"
    readonly property color ground: night ? "#20232d" : "#ffffff"
    readonly property color zenith: night ? "#101218" : "#dce2ea"
    camera: PerspectiveCamera {
        position: studio.rig.position
        eulerRotation: Qt.vector3d(-studio.rig.pitch, studio.rig.yaw, 0)
        fieldOfView: studio.rig.fov
        clipNear: 0.5
        clipFar: 400
    }
    DirectionalLight {
        eulerRotation: Qt.vector3d(-52, -34, 0)
        brightness: studio.night ? 0.5 : 0.62
        castsShadow: true
        shadowMapQuality: Light.ShadowMapQualityVeryHigh
        softShadowQuality: Light.PCF64
        pcfFactor: 0.22
        shadowMapFar: 90
        shadowBias: 0.08
        shadowFactor: 100
    }
    Kit { id: kit; night: studio.night }
    Model {
        source: "#Sphere"
        position: studio.rig.position
        scale: Qt.vector3d(3, 3, 3)
        castsShadows: false
        receivesShadows: false
        materials: CustomMaterial {
            property color haze: studio.haze
            property color zenith: studio.zenith
            cullMode: Material.NoCulling
            vertexShader: "shaders/floor.vert"
            fragmentShader: "shaders/sky.frag"
        }
    }
    Model {
        source: "#Rectangle"
        eulerRotation.x: -90
        scale: Qt.vector3d(3, 3, 1)
        castsShadows: false
        depthBias: 200
        materials: CustomMaterial {
            property color haze: studio.haze
            property color tint: studio.ground
            property real shade: studio.night ? 0.4 : 0.2
            property real gloss: studio.night ? 0.1 : 0.07
            sourceBlend: CustomMaterial.SrcAlpha
            destinationBlend: CustomMaterial.OneMinusSrcAlpha
            sourceAlphaBlend: CustomMaterial.One
            destinationAlphaBlend: CustomMaterial.OneMinusSrcAlpha
            vertexShader: "shaders/floor.vert"
            fragmentShader: "shaders/floor.frag"
        }
    }
    Repeater3D {
        model: studio.stations
        Station {
            kit: kit
            time: studio.time
            yaw: studio.rig.yaw
            motion: studio.motion
            selected: studio.selected
            tile: studio.tile
        }
    }
}
