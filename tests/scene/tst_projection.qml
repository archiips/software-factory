import QtQuick
import QtTest
import "../../src/desktop"

Item {
    width: 900
    height: 480
    Room {
        id: room
        anchors.fill: parent
        use3D: true
        motion: false
        tasks: Array.from({ length: 6 }, (_, i) => ({
            project: i < 3 ? "First" : "Second", job: "Task " + i,
            status: "Running", tone: i, summary: "Activity " + i
        }))
        current: 0
        onChosen: index => current = index
    }
    TestCase {
        name: "Perspective"
        when: windowShown
        function torso(station) { return room.camera.project(station.bot.x, 1.6, station.bot.z) }
        function init() { tryVerify(() => room.rendered) }
        function test_overlayMatchesScene() {
            for (const low of [false, true]) {
                room.frame(low)
                waitForRendering(room)
                for (const s of room.plan.stations) {
                    const drawn = room.scene.mapFrom3DScene(Qt.vector3d(s.bot.x, 1.6, s.bot.z))
                    fuzzyCompare(torso(s).x, drawn.x, 1)
                    fuzzyCompare(torso(s).y, drawn.y, 1)
                }
            }
        }
        function test_select() {
            room.frame(false)
            for (const s of room.plan.stations) {
                mouseClick(room, torso(s).x, torso(s).y)
                compare(room.current, s.id)
                wait(500)
            }
        }
        function test_orbitZoomAndReset() {
            room.frame(false)
            const yaw = room.camera.yaw
            mouseDrag(room, 450, 440, 120, 0)
            verify(room.camera.yaw < yaw)
            mouseWheel(room, 450, 240, 0, 240)
            tryVerify(() => room.camera.zoom > 1)
            room.forceActiveFocus()
            keyClick(Qt.Key_0)
            compare(room.camera.zoom, 1)
            compare(room.camera.yaw, yaw)
        }
    }
}
