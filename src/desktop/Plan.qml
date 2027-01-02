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
    readonly property var ledger: ({})
    property var saved: ({})
    signal seated(var seats)
    onChairsChanged: Qt.callLater(publish)
    function publish() {
        if (!tasks.length)
            return
        const places = {}
        for (const project of Object.keys(ledger)) {
            places[project] = {}
            for (const [name, seat] of ledger[project])
                places[project][name] = seat
        }
        seated(places)
    }
    readonly property var chairs: {
        const present = new Map()
        tasks.forEach((task, id) => {
            const crew = present.get(task.project) ?? new Map()
            let name = task.key ?? task.agent ?? "Agent"
            while (crew.has(name))
                name += "+"
            present.set(task.project, crew.set(name, id))
        })
        const result = Array(tasks.length)
        for (const project of Object.keys(ledger))
            if (!present.has(project))
                delete ledger[project]
        for (const [project, crew] of present) {
            const limit = Math.ceil(crew.size / budget) * budget
            const seated = new Map()
            const taken = new Set()
            for (const [name, seat] of [...ledger[project] ?? [], ...Object.entries(saved[project] ?? {})]) {
                if (!crew.has(name) || seated.has(name) || taken.has(seat) || !Number.isInteger(seat) || seat < 0 || seat >= limit)
                    continue
                seated.set(name, seat)
                taken.add(seat)
            }
            let free = 0
            for (const [name, id] of crew) {
                if (!seated.has(name)) {
                    while (taken.has(free))
                        ++free
                    taken.add(free)
                    seated.set(name, free)
                }
                result[id] = seated.get(name)
            }
            ledger[project] = seated
        }
        return result
    }
    readonly property var teams: {
        const found = new Map()
        tasks.forEach((task, id) => {
            const part = Math.floor(chairs[id] / budget)
            const parts = found.get(task.project) ?? []
            parts[part] = [...parts[part] ?? [], id]
            found.set(task.project, parts)
        })
        return [...found].reduce((all, [project, parts]) => {
            const total = parts.reduce((sum, ids) => sum + ids.length, 0)
            return all.concat(parts.filter(ids => ids).map(ids => ({project, ids, total})))
        }, [])
    }
    readonly property var pages: {
        const found = []
        let room = 0
        for (const team of teams) {
            if (team.ids.length > room) {
                found.push({ids: [], teams: []})
                room = budget
            }
            const last = found[found.length - 1]
            last.teams.push(team)
            last.ids.push(...team.ids)
            room -= team.ids.length
        }
        return found
    }
    readonly property int page: Math.max(0, pages.findIndex(p => p.ids.includes(current)))
    readonly property var groups: {
        const shown = pages[page]?.teams ?? []
        const across = shown.length < 4 ? shown.length : Math.ceil(shown.length / 2)
        const shapes = shown.map(team => {
            const spots = team.ids.map(id => {
                const chair = chairs[id] % budget
                const [across, along] = seats[chair]
                return {id, chair, x: (across + (along % 2 ? 0.5 : 0)) * (tile.x + gap), z: along * (tile.y + gap)}
            })
            const xs = spots.map(s => s.x)
            const zs = spots.map(s => s.z)
            const mid = {x: (Math.min(...xs) + Math.max(...xs)) / 2, z: (Math.min(...zs) + Math.max(...zs)) / 2}
            return {team, spots: spots.map(s => ({id: s.id, chair: s.chair, x: s.x - mid.x, z: s.z - mid.z})), wide: Math.max(...xs) - mid.x + tile.x / 2, deep: Math.max(...zs) - mid.z + tile.y / 2}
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
                result.push({project: p.shape.team.project, total: p.shape.team.total, x: p.x - (x - aisle) / 2, z: p.z, wide: p.shape.wide, deep: p.shape.deep, spots: p.shape.spots})
            behind -= deep * 2 + aisle
        }
        return result
    }
    readonly property var stations: {
        const result = []
        for (const group of groups)
            for (const spot of group.spots) {
                const covered = (x, z) => group.spots.some(o => Math.abs(spot.x + x - o.x) < tile.x / 2 && Math.abs(spot.z + z - o.z) < tile.y / 2)
                const corners = [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([x, z]) => covered(x * (tile.x / 2 + 0.3), z * (tile.y / 2 - 0.3)) || covered(x * (tile.x / 2 - 0.3), z * (tile.y / 2 + 0.3)) ? 0.28 : 1.15)
                const id = spot.id
                const task = tasks[id]
                if (!task)
                    continue
                const heading = headings[spot.chair]
                const x = group.x + spot.x
                const z = group.z + spot.z
                const ahead = Qt.vector2d(Math.sin(heading * Math.PI / 180), Math.cos(heading * Math.PI / 180))
                const seat = ahead.times(-0.62)
                const front = Qt.vector2d(-ahead.x * 1.45, 0.95)
                const stand = task.tone === 0 ? front : seat
                result.push({id, task, x, z, heading, ahead, seat, front, corners, look: spot.chair + groups.indexOf(group) * 2, bot: {x: x + stand.x, z: z + stand.y}})
            }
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
