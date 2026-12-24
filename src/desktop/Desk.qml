pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: desk
    required property int tone
    implicitWidth: height * 1.65
    Canvas {
        width: parent.height
        height: width * 0.28
        y: parent.height * 0.77
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.scale(1, height / width)
            const r = width / 2
            const shade = ctx.createRadialGradient(r, r, 0, r, r, r)
            shade.addColorStop(0, "#660e0e17")
            shade.addColorStop(1, "#000e0e17")
            ctx.fillStyle = shade
            ctx.fillRect(0, 0, width, width)
        }
    }
    Image {
        id: robot
        objectName: "bot"
        readonly property bool raised: desk.tone === 0
        height: parent.height
        width: height
        source: "art/studio/" + desk.tone + ".png"
        mipmap: true
    }
    Image {
        visible: !robot.raised
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: parent.height * 0.94
        height: width
        source: "art/studio/desk.png"
        mipmap: true
    }
}
