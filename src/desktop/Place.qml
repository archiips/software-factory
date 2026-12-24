pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

Row {
    id: place
    property var project: ({})
    property var projects: []
    property bool fixed: false
    property string about: ""
    signal picked(string project)
    signal more
    spacing: 8
    Theme { id: theme }
    AbstractButton {
        id: tag
        objectName: "place"
        width: Math.min(260, words.implicitWidth + 24)
        height: 30
        enabled: !place.fixed
        activeFocusOnTab: !place.fixed
        Accessible.role: place.fixed ? Accessible.StaticText : Accessible.ButtonMenu
        Accessible.name: "Project: " + (place.project.name ?? "")
        Keys.onReturnPressed: clicked()
        Keys.onDownPressed: clicked()
        onClicked: menu.open()
        background: Rectangle { radius: 10; color: theme.picked; border.width: tag.visualFocus ? 2 : tag.hovered || menu.visible ? 1 : 0; border.color: tag.visualFocus ? theme.focusRing : theme.quiet }
        contentItem: Item {
            Row {
                id: words
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 7
                Mark { drawing: "M1.5 4a1.2 1.2 0 0 1 1.2-1.2h3.4l1.6 1.8h5.6a1.2 1.2 0 0 1 1.2 1.2v6.2a1.2 1.2 0 0 1-1.2 1.2H2.7a1.2 1.2 0 0 1-1.2-1.2z" }
                Copy { objectName: "projectName"; anchors.verticalCenter: parent.verticalCenter; width: Math.min(implicitWidth, 190); elide: Text.ElideRight; font.pixelSize: 13; font.weight: Font.Medium; text: place.project.name ?? "" }
                Mark { visible: !place.fixed; drawing: "M4.5 6.5l3.5 3.5l3.5-3.5" }
            }
        }
        HoverHandler { enabled: !place.fixed; cursorShape: Qt.PointingHandCursor }
        Popup {
            id: menu
            objectName: "projects"
            y: tag.height + 6
            width: 320
            height: Math.min(300, options.contentHeight + 16)
            padding: 8
            focus: true
            onOpened: { options.currentIndex = Math.max(0, place.projects.findIndex(entry => entry.id === place.project.id)); options.forceActiveFocus() }
            onClosed: tag.forceActiveFocus()
            background: Rectangle { radius: 16; color: theme.panel; border.color: theme.line }
            contentItem: ListView {
                id: options
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true
                model: place.projects.length + 1
                function pick(index: int): void {
                    menu.close()
                    if (index < place.projects.length)
                        place.picked(place.projects[index].id)
                    else
                        place.more()
                }
                Keys.onReturnPressed: pick(currentIndex)
                delegate: AbstractButton {
                    id: option
                    required property int index
                    readonly property var entry: place.projects[index] ?? null
                    objectName: "option" + index
                    width: options.width
                    height: entry ? 52 : 40
                    padding: 0
                    Accessible.role: Accessible.MenuItem
                    Accessible.name: name.text + (hint.visible ? ", " + hint.text : "")
                    onClicked: options.pick(index)
                    background: Rectangle { radius: 10; color: option.hovered || options.currentIndex === option.index ? theme.floor : "transparent" }
                    contentItem: Item {
                        Copy { id: name; x: 12; y: option.entry ? 7 : 10; width: parent.width - 24; elide: Text.ElideRight; font.weight: Font.Medium; text: option.entry ? option.entry.name : "Add your own project" }
                        Copy { id: hint; x: 12; anchors.top: name.bottom; width: parent.width - 24; visible: option.entry !== null; elide: Text.ElideMiddle; font.pixelSize: 12; color: option.entry && !option.entry.ruled ? theme.attention : theme.quiet; text: !option.entry ? "" : !option.entry.real ? "A safe folder for trying things" : option.entry.ruled ? option.entry.folder : "Its rules aren't on yet" }
                    }
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                }
            }
        }
    }
    Copy { objectName: "placeAbout"; visible: text !== ""; anchors.verticalCenter: parent.verticalCenter; color: theme.quiet; text: place.about }
    component Mark: Shape {
        id: mark
        required property string drawing
        anchors.verticalCenter: parent?.verticalCenter
        width: 16
        height: 16
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: theme.ink
            fillColor: "transparent"
            strokeWidth: 1.5
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: mark.drawing }
        }
    }
}
