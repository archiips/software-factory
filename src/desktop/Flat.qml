pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: flat
    required property var tasks
    required property int current
    signal chosen(int index)
    clip: true
    property real zoom: 1
    property real panX: 0
    property real panY: 0
    function fit() {
        zoom = 1
        panX = panY = 0
    }
    function constrain(value: real, extent: real): real {
        const limit = extent * (zoom - 1) / 2
        return Math.max(-limit, Math.min(limit, value))
    }
    function magnify(factor: real, x: real, y: real) {
        const old = zoom
        zoom = Math.max(1, Math.min(2.4, zoom * factor))
        const ratio = zoom / old
        panX = constrain(panX * ratio + (x - width / 2) * (1 - ratio), width)
        panY = constrain(panY * ratio + (y - height / 2) * (1 - ratio), height)
    }
    onPageChanged: fit()
    WheelHandler {
        target: null
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => flat.magnify(Math.exp(event.angleDelta.y / 650), event.x, event.y)
    }
    DragHandler {
        target: null
        enabled: flat.zoom > 1
        onTranslationChanged: delta => {
            flat.panX = flat.constrain(flat.panX + delta.x, flat.width)
            flat.panY = flat.constrain(flat.panY + delta.y, flat.height)
        }
    }
    onCurrentChanged: {
        const spot = places.find(p => p.id === current)
        if (spot && zoom > 1) {
            panX = constrain((width / 2 - spot.cx) * zoom, width)
            panY = constrain((height / 2 - spot.top - (spot.size + 35) / 2) * zoom, height)
        }
    }
    onWidthChanged: fit()
    onHeightChanged: fit()
    WheelHandler {
        target: null
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => flat.magnify(Math.exp(event.angleDelta.y / 650), event.x, event.y)
    }
    DragHandler {
        target: null
        enabled: flat.zoom > 1
        onTranslationChanged: delta => {
            flat.panX = flat.constrain(flat.panX + delta.x, flat.width)
            flat.panY = flat.constrain(flat.panY + delta.y, flat.height)
        }
    }
    property bool keyed: false
    readonly property int columns: tasks.length > 6 ? 5 : 3
    readonly property var rows: {
        const result = []
        let start = 0
        while (start < tasks.length) {
            const project = tasks[start].project
            let end = start + 1
            while (end < tasks.length && tasks[end].project === project) ++end
            for (let i = start; i < end; i += columns)
                result.push({project, start: i, count: Math.min(columns, end - i), total: end - start})
            start = end
        }
        return result
    }
    readonly property var pages: {
        const result = []
        for (let i = 0; i < rows.length; i += 2)
            result.push({start: rows[i].start, count: rows[i].count + (rows[i + 1]?.count ?? 0)})
        return result
    }
    readonly property int page: Math.max(0, Math.floor(rows.findIndex(r => current >= r.start && current < r.start + r.count) / 2))
    readonly property var shown: rows.slice(page * 2, page * 2 + 2)
    readonly property bool clusters: shown.length === 2 && shown[0].project !== shown[1].project
                                     && shown.every(row => row.count <= 3)
    readonly property real pitch: height / Math.max(1, shown.length)
    readonly property var places: {
        const result = []
        for (let line = 0; line < shown.length; ++line) {
            const row = shown[line]
            const span = Math.min(width / row.count, 290)
            const step = span * 0.92
            for (let j = 0; j < row.count; ++j) {
                const id = row.start + j
                if (clusters) {
                    const center = width * (line + 0.5) / 2
                    const back = row.count === 3 && j === 1
                    const side = row.count === 1 || back ? 0 : j === 0 ? -1 : 1
                    const cx = center + (side * 0.136 + (line ? 0.012 : -0.012)) * width
                    const size = Math.min(width * (back ? 0.12 : 0.139), height * (back ? 0.29 : 0.35))
                    const depth = line ? -0.035 : 0.035
                    const top = back ? Math.max(26, height * (0.515 + depth) - size - 35)
                                     : Math.min(height - size - 36, height * ((side > 0 ? 0.455 : 0.525) + depth))
                    const base = top + (back ? 35 : 0) + size * 0.92
                    result.push({id, task: tasks[id], cx, top, size, width: width * 0.222, base,
                                 below: !back})
                    continue
                }
                const cx = width / 2 + (j - (row.count - 1) / 2) * step + (line ? 1 : -1) * span * 0.035
                const top = pitch * line + 23 + (j % 2) * 8
                const size = Math.max(48, Math.min(span * 0.56, pitch - 69) * (line ? 1 : 0.91))
                result.push({id, task: tasks[id], cx, top, size, width: step - 2, base: top + 35 + size * 0.92})
            }
        }
        return result
    }
    Theme { id: theme }
    Canvas {
        width: flat.width
        height: flat.height
        x: flat.panX
        y: flat.panY
        scale: flat.zoom
        property bool night: theme.dark
        onNightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            ctx.fillStyle = night ? "#acb2cc" : "#838291"
            for (let z = 0.4; z < 1.6; z += 0.04) {
                const y = height * z * z * 0.39
                for (let x = width / 2 % (24 * z); x < width; x += 24 * z) {
                    ctx.globalAlpha = Math.sin(Math.PI * y / height) * 0.32
                    ctx.fillRect(x, y, z * 1.6, z * 1.6)
                }
            }
        }
    }
    Repeater {
        model: flat.shown
        Copy {
            required property var modelData
            required property int index
            y: flat.panY + flat.height / 2 + ((flat.clusters ? 5 : index * flat.pitch) - flat.height / 2) * flat.zoom
            x: flat.panX + flat.width / 2 + (flat.clusters ? (index - 0.5) * flat.width / 2 * flat.zoom : 0) - width / 2
            width: flat.clusters ? flat.width / 2 : flat.width - 44
            horizontalAlignment: flat.clusters ? Text.AlignHCenter : Text.AlignLeft
            text: modelData.project + "   " + modelData.total + (flat.rows.length > 2 ? "      ·      " + (flat.page + 1) + " / " + Math.ceil(flat.rows.length / 2) : "")
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
    }
    Repeater {
        model: flat.places
        Rectangle {
            id: seat
            required property var modelData
            readonly property var task: modelData.task
            readonly property int index: modelData.id
            readonly property bool current: flat.current === index
            objectName: "seat" + index
            readonly property var bounds: modelData
            x: flat.panX + flat.width / 2 + (bounds.cx - flat.width / 2) * flat.zoom - width / 2
            y: flat.panY + flat.height / 2 + (bounds.top - flat.height / 2) * flat.zoom
            width: modelData.width * flat.zoom
            height: (bounds.size + 35) * flat.zoom
            radius: 18
            color: "transparent"
            border.width: 2
            border.color: current && flat.keyed ? theme.focusRing : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: task.summary
            Accessible.selected: current
            Desk {
                anchors.horizontalCenter: parent.horizontalCenter
                y: seat.modelData.below ? 0 : 35 * flat.zoom
                height: seat.modelData.size * flat.zoom
                tone: seat.task.tone
                anchors.horizontalCenterOffset: tone === 0 ? height * 0.26 : 0
            }
            Column {
                id: label
                objectName: "label"
                x: 2
                width: parent.width - 4
                y: seat.modelData.below ? seat.modelData.size * flat.zoom : 35 * (flat.zoom - 1)
                spacing: 1
                Copy { width: parent.width; text: seat.task.job; font.pixelSize: 13; color: seat.current || hot.hovered ? theme.focusRing : theme.ink; font.weight: Font.Medium; elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter }
                Copy {
                    objectName: "status"
                    width: parent.width
                    text: seat.task.status
                    font.pixelSize: 13
                    font.weight: seat.task.tone === 0 || seat.task.tone === 3 ? Font.Medium : Font.Normal
                    color: seat.task.tone === 0 ? theme.attention : seat.task.tone === 3 ? theme.danger : theme.quiet
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignHCenter
                }
            }
            HoverHandler { id: hot; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: flat.chosen(seat.index) }
        }
    }
}
