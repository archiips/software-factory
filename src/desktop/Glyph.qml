import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

Button {
    id: glyph
    required property string drawing
    property bool solid: false
    Theme { id: theme }
    width: 36
    height: 36
    padding: 8
    opacity: enabled ? 1 : 0.4
    Accessible.name: text
    ToolTip.text: text
    ToolTip.visible: hovered
    ToolTip.delay: 500
    Keys.onReturnPressed: clicked()
    background: Rectangle {
        radius: 12
        color: glyph.hovered ? theme.floor : "transparent"
        border.width: 2
        border.color: glyph.visualFocus ? theme.focusRing : "transparent"
    }
    contentItem: Item {
        id: mark
        property color color: theme.ink
        Shape {
            anchors.centerIn: parent
            width: 20
            height: 20
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: glyph.solid ? "transparent" : mark.color
                fillColor: glyph.solid ? mark.color : "transparent"
                strokeWidth: 1.7
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: glyph.drawing }
            }
        }
    }
}
