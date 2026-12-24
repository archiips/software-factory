import QtQuick
import QtTest
import "../../src/desktop"

Item {
    width: 400
    height: 360
    Plan { id: plan; tasks: [{project: "First", tone: 1}] }
    Rig { id: rig; width: 400; height: 360; points: plan.outline }
    Studio {
        id: scene
        anchors.fill: parent
        rig: rig
        tile: plan.tile
        stations: plan.stations
        selected: 0
        night: false
        motion: true
    }
    TestCase {
        name: "SceneMotion"
        when: windowShown
        function test_pause() {
            waitForRendering(scene)
            wait(500)
            const animated = grabImage(scene)
            wait(550)
            verify(!animated.equals(grabImage(scene)))
            scene.motion = false
            wait(250)
            const paused = grabImage(scene)
            wait(550)
            verify(paused.equals(grabImage(scene)))
        }
    }
}
