import QtQuick
import QtTest
import "../../src/desktop"

Item {
    Plan { id: plan }
    Rig { id: rig; width: 1280; height: 820; left: 134; right: 70; top: 110; bottom: 190; points: plan.outline; yaw: -13; pitch: 22 }
    TestCase {
        name: "Plan"
        function fill(sizes) {
            plan.current = 0
            plan.tasks = sizes.reduce((all, size, team) => all.concat(Array.from({length: size}, () => ({project: "Team " + team, tone: 1}))), [])
        }
        function init() {
            fill([])
            rig.yaw = -13
            rig.pitch = 22
            rig.fit()
        }
        function test_growthKeepsSeats() {
            let before = []
            for (let size = 1; size <= 10; ++size) {
                fill([size])
                const spots = plan.stations.map(s => ({x: s.x - plan.stations[0].x, z: s.z - plan.stations[0].z, heading: s.heading}))
                compare(spots.length, size)
                before.forEach((spot, i) => {
                    fuzzyCompare(spots[i].x, spot.x, 0.001)
                    fuzzyCompare(spots[i].z, spot.z, 0.001)
                    compare(spots[i].heading, spot.heading)
                })
                before = spots
            }
        }
        function test_tilesStayApart_data() {
            return [{tag: "one", sizes: [1]}, {tag: "uneven", sizes: [7, 3]}, {tag: "three", sizes: [4, 2, 3]},
                    {tag: "six", sizes: [2, 1, 2, 1, 2, 2]}, {tag: "ten", sizes: [1, 1, 1, 1, 1, 1, 1, 1, 1, 1]}]
        }
        function test_tilesStayApart(data) {
            fill(data.sizes)
            const seats = plan.stations
            for (const a of seats)
                for (const b of seats)
                    if (a.id < b.id) {
                        const apart = Math.max(Math.abs(a.x - b.x) - plan.tile.x, Math.abs(a.z - b.z) - plan.tile.y)
                        verify(apart > (a.task.project === b.task.project ? 0.1 : 2), a.id + " and " + b.id + " are " + apart)
                    }
        }
        function test_pages() {
            fill([6, 5, 23])
            compare(plan.pages.map(p => p.count), [6, 5, 10, 10, 3])
            compare(plan.pages.map(p => p.start), [0, 6, 11, 21, 31])
            plan.current = 33
            compare(plan.page, 4)
            compare(plan.stations.map(s => s.id), [31, 32, 33])
            compare(plan.groups[0].total, 23)
        }
        function test_fitContainsEveryTile() {
            for (const sizes of [[1], [7, 3], [4, 2, 3], [2, 1, 2, 1, 2, 2]]) {
                fill(sizes)
                for (const yaw of [-170, -80, -13, 45, 120])
                    for (const pitch of [4, 22, 62]) {
                        rig.yaw = yaw
                        rig.pitch = pitch
                        for (const p of plan.outline) {
                            const at = rig.project(p.x, p.y, p.z)
                            verify(at.x > rig.left - 1 && at.x < rig.width - rig.right + 1 && at.y > rig.top - 1 && at.y < rig.height - rig.bottom + 1, sizes + " at " + yaw + ", " + pitch + " gives " + at)
                        }
                    }
            }
        }
        function test_groundReversesProject() {
            fill([4, 3])
            for (const s of plan.stations) {
                const at = rig.project(s.x, 0, s.z)
                const back = rig.ground(at.x, at.y)
                fuzzyCompare(back.x, s.x, 0.01)
                fuzzyCompare(back.y, s.z, 0.01)
            }
        }
        function test_zoomHoldsPointer() {
            fill([4, 3])
            const s = plan.stations[2]
            const at = rig.project(s.x, 0, s.z)
            rig.magnify(1.8, at.x, at.y)
            const after = rig.project(s.x, 0, s.z)
            fuzzyCompare(after.x, at.x, 1)
            fuzzyCompare(after.y, at.y, 1)
            verify(after.z > at.z * 1.3)
            rig.magnify(99, at.x, at.y)
            compare(rig.zoom, rig.furthest)
            rig.magnify(0.001, at.x, at.y)
            compare(rig.zoom, 1)
        }
    }
}
