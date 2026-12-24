import QtQuick

QtObject {
    id: rig
    property real width: 1
    property real height: 1
    property real left: 60
    property real right: 60
    property real top: 100
    property real bottom: 130
    property real yaw: 0
    property real pitch: 24
    property real zoom: 1
    property point pivot: Qt.point(0, 0)
    property var points: []
    property real nearest: 15
    readonly property real fov: 34
    readonly property real furthest: 5
    readonly property real focal: height / 2 / Math.tan(fov * Math.PI / 360)
    readonly property real sinYaw: Math.sin(yaw * Math.PI / 180)
    readonly property real cosYaw: Math.cos(yaw * Math.PI / 180)
    readonly property real sinPitch: Math.sin(pitch * Math.PI / 180)
    readonly property real cosPitch: Math.cos(pitch * Math.PI / 180)
    readonly property vector3d fitted: {
        if (!points.length || width < 2 || height < 2)
            return Qt.vector3d(0, 0, nearest)
        const reach = [(width / 2 - left) / focal, (width / 2 - right) / focal, (height / 2 - bottom) / focal, (height / 2 - top) / focal].map(r => Math.max(0.05, r))
        const extreme = [Infinity, -Infinity, Infinity, -Infinity]
        let depth = 0
        for (const p of points) {
            const v = facing(p.x, p.y, p.z)
            extreme[0] = Math.min(extreme[0], v.x - reach[0] * v.z)
            extreme[1] = Math.max(extreme[1], v.x + reach[1] * v.z)
            extreme[2] = Math.min(extreme[2], v.y - reach[2] * v.z)
            extreme[3] = Math.max(extreme[3], v.y + reach[3] * v.z)
            depth += v.z / points.length
        }
        const far = Math.max(depth + nearest, (extreme[1] - extreme[0]) / (reach[0] + reach[1]), (extreme[3] - extreme[2]) / (reach[2] + reach[3]))
        return Qt.vector3d((extreme[1] + extreme[0] + (reach[0] - reach[1]) * far) / 2, (extreme[3] + extreme[2] + (reach[2] - reach[3]) * far) / 2, far)
    }
    readonly property vector3d eye: {
        const hold = facing(pivot.x, 0, pivot.y)
        return hold.plus(fitted.minus(hold).times(1 / zoom))
    }
    readonly property vector3d position: Qt.vector3d(
        eye.x * cosYaw - eye.y * sinYaw * sinPitch + eye.z * sinYaw * cosPitch,
        eye.y * cosPitch + eye.z * sinPitch,
        -eye.x * sinYaw - eye.y * cosYaw * sinPitch + eye.z * cosYaw * cosPitch)
    function facing(x: real, y: real, z: real): vector3d {
        const ahead = x * sinYaw + z * cosYaw
        return Qt.vector3d(x * cosYaw - z * sinYaw, y * cosPitch - ahead * sinPitch, y * sinPitch + ahead * cosPitch)
    }
    function project(x: real, y: real, z: real): vector3d {
        const v = facing(x, y, z)
        const scale = focal / Math.max(0.1, eye.z - v.z)
        return Qt.vector3d(width / 2 + (v.x - eye.x) * scale, height / 2 - (v.y - eye.y) * scale, scale)
    }
    function ground(x: real, y: real): point {
        const across = (x - width / 2) / focal
        const up = (height / 2 - y) / focal
        const fall = Math.min(-0.02, up * cosPitch - sinPitch)
        const reach = Math.min(60, position.y / -fall)
        const ahead = -up * sinPitch - cosPitch
        return Qt.point(position.x + (across * cosYaw + ahead * sinYaw) * reach, position.z + (ahead * cosYaw - across * sinYaw) * reach)
    }
    function settle(x: real, z: real) {
        const reach = points.reduce((r, p) => [Math.min(r[0], p.x), Math.max(r[1], p.x), Math.min(r[2], p.z), Math.max(r[3], p.z)], [0, 0, 0, 0])
        pivot = Qt.point(Math.max(reach[0], Math.min(reach[1], x)), Math.max(reach[2], Math.min(reach[3], z)))
    }
    function magnify(factor: real, x: real, y: real) {
        const next = Math.max(1, Math.min(furthest, zoom * factor))
        const spot = ground(x, y)
        const ratio = zoom / next
        const slack = 1 - 1 / next
        if (slack > 0.001)
            settle((pivot.x * (1 - 1 / zoom) * ratio + spot.x * (1 - ratio)) / slack, (pivot.y * (1 - 1 / zoom) * ratio + spot.y * (1 - ratio)) / slack)
        zoom = next
    }
    function pan(from: point, to: point) {
        if (zoom <= 1)
            return
        const start = ground(from.x, from.y)
        const end = ground(to.x, to.y)
        const slack = 1 - 1 / zoom
        settle(pivot.x + (start.x - end.x) / slack, pivot.y + (start.y - end.y) / slack)
    }
    function centre(x: real, z: real) {
        const spot = project(x, 1.6, z)
        pan(Qt.point(spot.x, spot.y), Qt.point((width + left - right) / 2, (height + top - bottom) / 2))
    }
    function fit() {
        zoom = 1
        pivot = Qt.point(0, 0)
    }
}
