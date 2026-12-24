import QtQuick
import QtTest
import "../../src/desktop"

Item {
    id: host
    width: 640
    height: 480
    property bool away: true
    readonly property var crew: [{project: "First", tone: 1, job: "Build", agent: "a", status: "Running", summary: "Build, a, Running"}]
    Room {
        id: room
        anchors.fill: parent
        visible: !host.away
        use3D: true
        tasks: host.crew
        current: 0
    }
    TestCase {
        name: "SceneKept"
        when: windowShown
        function test_oneSceneForEveryVisit() {
            verify(!room.rendered)
            host.away = false
            tryVerify(() => room.rendered)
            const scene = room.scene
            verify(scene.lively)
            host.away = true
            wait(50)
            compare(room.scene, scene)
            verify(!scene.lively)
            const stopped = scene.time
            wait(200)
            compare(scene.time, stopped)
            host.away = false
            compare(room.scene, scene)
            verify(scene.lively)
            room.use3D = false
            tryVerify(() => !room.rendered)
        }
    }
}
