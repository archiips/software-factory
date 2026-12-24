import QtQuick
import QtQuick.Shapes

Row {
    id: place
    required property string name
    property string about: ""
    spacing: 8
    Accessible.role: Accessible.StaticText
    Accessible.name: "Project: " + name
    Theme { id: theme }
    Rectangle {
        width: tag.width + 24
        height: 30
        radius: 10
        color: theme.picked
        Row {
            id: tag
            x: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 7
            Shape {
                anchors.verticalCenter: parent.verticalCenter
                width: 16
                height: 16
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: theme.ink
                    fillColor: "transparent"
                    strokeWidth: 1.5
                    joinStyle: ShapePath.RoundJoin
                    PathSvg { path: "M1.5 4a1.2 1.2 0 0 1 1.2-1.2h3.4l1.6 1.8h5.6a1.2 1.2 0 0 1 1.2 1.2v6.2a1.2 1.2 0 0 1-1.2 1.2H2.7a1.2 1.2 0 0 1-1.2-1.2z" }
                }
            }
            Copy { objectName: "projectName"; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 13; font.weight: Font.Medium; text: place.name }
        }
    }
    Copy { visible: text !== ""; anchors.verticalCenter: parent.verticalCenter; color: theme.quiet; text: place.about }
}
