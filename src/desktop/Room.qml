pragma ComponentBehavior: Bound
import QtQuick

FocusScope {
    id: room
    required property var tasks
    required property int current
    property bool use3D: false
    property bool motion: true
    property real leftGap: 0
    property real rightGap: 0
    property real topGap: 0
    property real bottomGap: 0
    property bool low: Qt.application.arguments.includes("--floor-view")
    property int hinted: -1
    property bool keyed: false
    property bool gliding: false
    property bool explored: false
    readonly property bool occupied: visible && tasks.length > 0
    property bool entered: false
    onOccupiedChanged: if (occupied) entered = true
    readonly property var scene: studio.item
    readonly property Flat flat: still.item as Flat
    readonly property bool rendered: studio.status === Loader.Ready
    readonly property alias plan: layout
    readonly property alias camera: rig
    signal chosen(int index)
    signal seated(var seats)
    property var seats: ({})
    clip: true
    activeFocusOnTab: true
    Accessible.role: Accessible.List
    Accessible.name: "Office"
    Theme { id: theme }
    Plan { id: layout; saved: room.seats; onSeated: seats => room.seated(seats); tasks: room.tasks; current: room.current; onPageChanged: rig.fit() }
    Rig {
        id: rig
        readonly property real home: room.low ? 9 : -13
        width: room.width
        height: room.height
        left: room.leftGap + 58
        right: room.rightGap + 58
        top: room.topGap + 34
        bottom: room.bottomGap + 40
        points: layout.outline
        yaw: home
        pitch: room.low ? 13 : 28
        Behavior on yaw { enabled: room.motion && room.gliding; NumberAnimation { duration: 620; easing.type: Easing.InOutCubic } }
        Behavior on pitch { enabled: room.motion && room.gliding; NumberAnimation { duration: 620; easing.type: Easing.InOutCubic } }
        Behavior on zoom { enabled: room.motion && room.gliding; NumberAnimation { duration: 480; easing.type: Easing.InOutCubic } }
        Behavior on pivot { enabled: room.motion && room.gliding; PropertyAnimation { duration: 480; easing.type: Easing.InOutCubic } }
    }
    function frame(lower: bool) {
        gliding = true
        low = lower
        rig.yaw = Qt.binding(() => rig.home)
        rig.pitch = Qt.binding(() => room.low ? 13 : 28)
        rig.fit()
        flat?.fit()
    }
    function pick(x: real, y: real): int {
        let best = 1
        let found = -1
        for (const station of layout.stations) {
            const torso = rig.project(station.bot.x, 1.7, station.bot.z)
            const score = Math.hypot((x - torso.x) / (torso.z * 0.95), (y - torso.y) / (torso.z * 1.85))
            if (score < best) {
                best = score
                found = station.id
            }
        }
        if (found >= 0)
            return found
        const spot = rig.ground(x, y)
        return layout.stations.find(s => Math.abs(spot.x - s.x) < layout.tile.x / 2 && Math.abs(spot.y - s.z) < layout.tile.y / 2)?.id ?? -1
    }
    function choose(index: int, byKey: bool) {
        keyed = byKey
        if (index >= 0 && index < tasks.length)
            chosen(index)
    }
    function climb(direction: int) {
        const here = layout.stations.find(s => s.id === current)
        if (!rendered || !here) {
            choose(current + direction * (flat?.columns ?? 1), true)
            return
        }
        const from = rig.project(here.x, 0, here.z)
        const reach = layout.stations
            .map(s => ({id: s.id, at: rig.project(s.x, 0, s.z)}))
            .filter(s => (s.at.y - from.y) * direction > 4)
            .map(s => ({id: s.id, far: Math.hypot(s.at.x - from.x, (s.at.y - from.y) * 2.4)}))
            .sort((a, b) => a.far - b.far)
        choose(reach.length ? reach[0].id : current + direction, true)
    }
    function turn(direction: int) {
        const pages = rendered ? layout.pages.map(p => p.ids) : (flat?.pages ?? []).map(p => Array.from({length: p.count}, (_, i) => p.start + i))
        const next = pages[pages.findIndex(ids => ids.includes(current)) + direction]
        if (next)
            choose(next[0], true)
    }
    onCurrentChanged: {
        const station = layout.stations.find(s => s.id === current)
        if (!rendered || !station || rig.zoom <= 1)
            return
        gliding = true
        rig.centre(station.bot.x, station.bot.z)
    }
    Keys.onLeftPressed: choose(current - 1, true)
    Keys.onRightPressed: choose(current + 1, true)
    Keys.onUpPressed: climb(-1)
    Keys.onDownPressed: climb(1)
    Keys.onPressed: event => {
        if (event.key === Qt.Key_PageDown)
            turn(1)
        else if (event.key === Qt.Key_PageUp)
            turn(-1)
        else if (event.key === Qt.Key_0)
            frame(low)
        else
            return
        event.accepted = true
    }
    Loader {
        id: studio
        anchors.fill: parent
        active: room.use3D && room.entered
        onActiveChanged: if (active) raise()
        Component.onCompleted: if (active && !item) raise()
        function raise() {
            setSource("Studio.qml", {
                rig: rig,
                tile: layout.tile,
                stations: Qt.binding(() => layout.stations),
                selected: Qt.binding(() => room.current),
                motion: Qt.binding(() => room.motion),
                night: Qt.binding(() => theme.dark)
            })
        }
    }
    Loader {
        id: still
        active: !room.rendered
        x: room.leftGap
        y: room.topGap
        width: room.width - room.leftGap - room.rightGap
        height: room.height - room.topGap - room.bottomGap
        sourceComponent: Flat {
            objectName: "flat"
            tasks: room.tasks
            current: room.current
            keyed: room.keyed && room.activeFocus
            onChosen: index => {
                room.choose(index, false)
                room.forceActiveFocus()
            }
        }
    }
    readonly property var signs: {
        if (!rendered)
            return []
        const clash = (a, b) => a.x < b.x + b.wide && b.x < a.x + a.wide && a.y < b.y + b.tall && b.y < a.y + a.tall
        const solid = tags.concat(layout.stations.map(s => {
            const crown = rig.project(s.bot.x, 3.3, s.bot.z)
            const sole = rig.project(s.bot.x, 0, s.bot.z)
            return {x: crown.x - crown.z * 0.8, y: crown.y, wide: crown.z * 1.6, tall: sole.y - crown.y}
        }))
        const placed = []
        for (const group of [...layout.groups].sort((a, b) => b.z - a.z)) {
            const edge = group.spots.reduce((all, p) => all.concat([[-1, 1], [1, 1], [1, -1], [-1, -1]].map(c => rig.project(group.x + p.x + c[0] * layout.tile.x / 2, 0, group.z + p.z + c[1] * layout.tile.y / 2))), [])
            const wide = group.project.length * 8.4 + (group.spots.length < group.total ? 66 : 26)
            const x = (Math.min(...edge.map(p => p.x)) + Math.max(...edge.map(p => p.x)) - wide) / 2
            const above = Math.min(...group.spots.map(p => rig.project(group.x + p.x, 3.7, group.z + p.z).y)) - 24
            const box = [Math.max(...edge.map(p => p.y)) + 8, above].map(y => ({group, x, y, wide, tall: 20})).find(b => !solid.concat(placed).some(o => clash(b, o)))
            if (box)
                placed.push(box)
        }
        return placed
    }
    Repeater {
        model: room.signs
        Row {
            id: sign
            required property var modelData
            objectName: "project " + modelData.group.project
            x: modelData.x + (modelData.wide - width) / 2
            y: modelData.y
            spacing: 7
            Copy { text: sign.modelData.group.project; font.pixelSize: 15; font.weight: Font.DemiBold }
            Copy { text: sign.modelData.group.spots.length < sign.modelData.group.total ? sign.modelData.group.spots.length + " of " + sign.modelData.group.total : sign.modelData.group.total; font.pixelSize: 15; color: theme.quiet }
        }
    }
    HoverHandler {
        id: pointer
        enabled: room.rendered
        cursorShape: drag.active ? Qt.ClosedHandCursor : room.pointed >= 0 ? Qt.PointingHandCursor : Qt.ArrowCursor
    }
    readonly property int pointed: pointer.hovered && !drag.active ? pick(pointer.point.position.x, pointer.point.position.y) : -1
    TapHandler {
        enabled: room.rendered
        onTapped: event => {
            const found = room.pick(event.position.x, event.position.y)
            if (found >= 0)
                room.choose(found, false)
            room.forceActiveFocus()
        }
        onDoubleTapped: event => {
            const found = layout.stations.find(s => s.id === room.pick(event.position.x, event.position.y))
            if (!found) {
                room.frame(room.low)
                return
            }
            room.gliding = false
            rig.magnify(2.4 / rig.zoom, event.position.x, event.position.y)
        }
    }
    DragHandler {
        id: drag
        target: null
        enabled: room.rendered
        property point last
        onActiveChanged: {
            last = centroid.position
            if (!active)
                return
            room.gliding = false
            room.explored = true
        }
        onCentroidChanged: {
            if (!active)
                return
            const now = centroid.position
            if (centroid.modifiers & Qt.ShiftModifier)
                rig.pan(last, now)
            else {
                rig.yaw -= (now.x - last.x) * 0.22
                rig.pitch = Math.max(4, Math.min(62, rig.pitch + (now.y - last.y) * 0.16))
            }
            last = now
        }
    }
    WheelHandler {
        target: null
        enabled: room.rendered
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            room.gliding = false
            room.explored = true
            rig.magnify(Math.exp(event.angleDelta.y / 700), event.x, event.y)
        }
    }
    PinchHandler {
        target: null
        enabled: room.rendered
        onScaleChanged: delta => {
            room.gliding = false
            rig.magnify(delta, centroid.position.x, centroid.position.y)
        }
    }
    readonly property var tags: {
        if (!rendered)
            return []
        const waiting = layout.stations.filter(s => s.task.wanted ?? s.task.tone === 0).map(s => s.id)
        const taken = []
        for (const id of new Set([current, hinted, pointed, ...waiting])) {
            const station = layout.stations.find(s => s.id === id)
            if (!station)
                continue
            const crown = rig.project(station.bot.x, 3.62, station.bot.z)
            if (crown.x < 0 || crown.x > width || crown.y > height)
                continue
            const full = id === hinted || id === pointed
            const title = !full && (station.task.wanted ?? station.task.tone === 0) ? station.task.status : station.task.job
            const wide = Math.min(210, Math.max(title.length, full ? station.task.status.length : 0) * 7.4 + 26)
            const tall = full ? 42 : 27
            const box = {id, task: station.task, full, title, wide, tall, x: Math.max(leftGap + 4, Math.min(width - rightGap - wide - 4, crown.x - wide / 2)), y: Math.max(topGap + 2, crown.y - tall - 3)}
            if (taken.every(t => box.x > t.x + t.wide + 4 || t.x > box.x + wide + 4 || box.y > t.y + t.tall + 4 || t.y > box.y + tall + 4))
                taken.push(box)
        }
        return taken
    }
    Repeater {
        model: room.tags
        Rectangle {
            id: tag
            required property var modelData
            readonly property bool current: modelData.id === room.current
            readonly property bool urgent: !modelData.full && (modelData.task.wanted ?? modelData.task.tone === 0)
            objectName: "tag" + modelData.id
            x: modelData.x
            y: modelData.y
            width: modelData.wide
            height: modelData.tall
            radius: 13
            color: urgent ? theme.attentionTint : theme.panel
            opacity: 0.96
            border.width: current && room.keyed && room.activeFocus ? 2 : 1
            border.color: current && room.keyed && room.activeFocus ? theme.focusRing : theme.line
            Column {
                anchors.centerIn: parent
                width: parent.width - 20
                Copy { width: parent.width; text: tag.modelData.title; font.pixelSize: 13; font.weight: Font.DemiBold; color: tag.urgent ? theme.attention : theme.ink; elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter }
                Copy { visible: tag.modelData.full; width: parent.width; text: tag.modelData.task.status; font.pixelSize: 12; font.weight: Font.Medium; color: tag.modelData.task.tone === 0 ? theme.attention : tag.modelData.task.tone === 3 ? theme.danger : theme.quiet; elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter }
            }
        }
    }
    Repeater {
        model: room.rendered ? layout.stations : []
        Item {
            required property var modelData
            readonly property vector3d crown: rig.project(modelData.bot.x, 3.4, modelData.bot.z)
            readonly property vector3d sole: rig.project(modelData.bot.x, 0, modelData.bot.z)
            objectName: "seat" + modelData.id
            x: crown.x - width / 2
            y: crown.y
            width: crown.z * 1.8
            height: sole.y - crown.y
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.task.summary
            Accessible.selected: modelData.id === room.current
            Accessible.onPressAction: room.choose(modelData.id, false)
        }
    }
}
