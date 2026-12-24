import QtQuick

QtObject {
    id: plan
    property var tasks: []
    property int current: 0
    property int budget: 10
    readonly property vector2d tile: Qt.vector2d(5.3, 4.3)
    readonly property real gap: 0.12
    readonly property real aisle: 6.2
    readonly property var seats: [[0, 0], [1, 0], [0, -1], [1, -1], [2, 0], [2, -1], [0, -2], [1, -2], [2, -2], [3, 0]]
    readonly property var headings: [104, -74, -70, 102, 76, -106, 74, -102, 100, -78]
    readonly property var teams: {
        const found = []
        for (let start = 0, end; start < tasks.length; start = end) {
            end = start + 1
            while (end < tasks.length && tasks[end].project === tasks[start].project)
                ++end
            for (let from = start; from < end; from += budget)
                found.push({project: tasks[start].project, start: from, count: Math.min(budget, end - from), total: end - start})
        }
        return found
    }
    readonly property var pages: {
        const found = []
        let room = 0
        for (const team of teams) {
            if (team.count > room) {
                found.push({start: team.start, count: 0, teams: []})
                room = budget
            }
            const last = found[found.length - 1]
            last.teams.push(team)
            last.count += team.count
            room -= team.count
        }
        return found
    }
    readonly property int page: Math.max(0, pages.findIndex(p => current >= p.start && current < p.start + p.count))
    readonly property var groups: {
        const shown = pages[page]?.teams ?? []
        const across = shown.length < 4 ? shown.length : Math.ceil(shown.length / 2)
        const shapes = shown.map(team => {
            const spots = seats.slice(0, team.count).map(s => ({x: s[0] * (tile.x + gap), z: s[1] * (tile.y + gap)}))
            const xs = spots.map(s => s.x)
            const zs = spots.map(s => s.z)
            const mid = {x: (Math.min(...xs) + Math.max(...xs)) / 2, z: (Math.min(...zs) + Math.max(...zs)) / 2}
            return {team, spots: spots.map(s => ({x: s.x - mid.x, z: s.z - mid.z})), wide: Math.max(...xs) - mid.x + tile.x / 2, deep: Math.max(...zs) - mid.z + tile.y / 2}
        })
        const result = []
        let behind = 0
        for (let row = 0; row * across < shapes.length; ++row) {
            const line = shapes.slice(row * across, (row + 1) * across)
            const deep = Math.max(...line.map(s => s.deep))
            let x = 0
            const placed = line.map((shape, i) => {
                const at = x + shape.wide
                x = at + shape.wide + aisle
                const depth = line.length === 1 ? 0 : line.length === 2 ? (i ? -4.6 : 4.6) : i % 2 ? -4.6 : 2.3
                return {shape, x: at, z: behind + depth}
            })
            for (const p of placed)
                result.push({project: p.shape.team.project, total: p.shape.team.total, start: p.shape.team.start, x: p.x - (x - aisle) / 2, z: p.z, wide: p.shape.wide, deep: p.shape.deep, spots: p.shape.spots})
            behind -= deep * 2 + aisle
        }
        return result
    }
    readonly property var stations: {
        const result = []
        for (const group of groups)
            group.spots.forEach((spot, i) => {
                const near = (across, along) => seats.slice(0, group.spots.length).some(s => s[0] === seats[i][0] + across && s[1] === seats[i][1] + along)
                const corners = [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(c => near(c[0], 0) || near(0, c[1]) ? 0.28 : 1.15)
                const id = group.start + i
                const task = tasks[id]
                if (!task)
                    return
                const heading = headings[i % headings.length]
                const x = group.x + spot.x
                const z = group.z + spot.z
                const ahead = Qt.vector2d(Math.sin(heading * Math.PI / 180), Math.cos(heading * Math.PI / 180))
                const seat = ahead.times(-0.62)
                const front = Qt.vector2d(-ahead.x * 1.45, 0.95)
                const stand = task.tone === 0 ? front : seat
                result.push({id, task, x, z, heading, ahead, seat, front, corners, look: i + groups.indexOf(group) * 2, bot: {x: x + stand.x, z: z + stand.y}})
            })
        return result
    }
    readonly property var outline: {
        const result = []
        for (const s of stations) {
            for (const [x, z] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) {
                result.push(Qt.vector3d(s.x + x * tile.x / 2, 0, s.z + z * tile.y / 2))
                result.push(Qt.vector3d(s.x + x * tile.x / 3, 3.3, s.z + z * tile.y / 4))
            }
        }
        return result
    }
}
