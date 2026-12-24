pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

FocusScope {
    id: finder
    required property var tasks
    property string project: ""
    property bool waiting: false
    readonly property alias query: field.text
    readonly property var projects: [...new Set(tasks.map(task => task.project))]
    readonly property string scope: projects.includes(project) ? project : ""
    readonly property bool narrowed: scope !== "" || waiting || query.trim() !== ""
    readonly property var shown: {
        const words = query.toLowerCase().split(/\s+/).filter(word => word)
        return tasks.filter(task => {
            const text = [task.job, task.agent, task.project, task.status].join(" ").toLowerCase()
            return (!scope || task.project === scope) && (!waiting || task.tone === 0) && words.every(word => text.includes(word))
        })
    }
    signal changed
    signal dismissed
    height: 40
    function search() {
        field.forceActiveFocus()
        field.selectAll()
    }
    function clear() {
        field.clear()
        project = ""
        waiting = false
        changed()
    }
    function cycle(by: int) {
        const all = ["", ...projects]
        project = all[(all.indexOf(scope) + by + all.length) % all.length]
        changed()
    }
    Theme { id: theme }
    component Chip: AbstractButton {
        id: chip
        required property int count
        width: Math.min(implicitWidth, 240)
        height: 34
        leftPadding: 14
        rightPadding: 14
        activeFocusOnTab: true
        Accessible.role: Accessible.CheckBox
        Accessible.name: text + ", " + count
        Accessible.checkable: true
        Accessible.checked: checked
        Keys.onReturnPressed: clicked()
        background: Rectangle {
            radius: 17
            color: chip.checked ? theme.ink : chip.hovered ? theme.floor : "transparent"
            border.width: chip.visualFocus ? 2 : 1
            border.color: chip.visualFocus ? theme.focusRing : chip.checked ? theme.ink : theme.line
        }
        contentItem: Copy {
            text: chip.text + "  " + chip.count
            font.pixelSize: 13
            font.weight: Font.Medium
            color: chip.checked ? theme.panel : theme.ink
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideMiddle
        }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    TextField {
        id: field
        objectName: "search"
        width: 240
        height: 34
        leftPadding: 36
        rightPadding: 34
        placeholderText: "Search sessions"
        placeholderTextColor: theme.quiet
        color: theme.ink
        selectionColor: theme.focusRing
        selectedTextColor: theme.panel
        font.family: "Mali"
        font.pixelSize: 14
        focus: true
        activeFocusOnTab: true
        Accessible.name: "Search sessions"
        background: Rectangle {
            radius: 17
            color: theme.panel
            border.width: field.activeFocus ? 2 : 1
            border.color: field.activeFocus ? theme.focusRing : theme.line
        }
        onTextEdited: finder.changed()
        Keys.onDownPressed: finder.dismissed()
        Keys.onReturnPressed: finder.dismissed()
        Keys.onEscapePressed: {
            if (text) {
                clear()
                finder.changed()
            } else
                finder.dismissed()
        }
        Rectangle { x: 14; y: 10; width: 11; height: 11; radius: 5.5; color: "transparent"; border.width: 1.7; border.color: theme.quiet }
        Rectangle { x: 23; y: 21; width: 6; height: 1.7; rotation: 45; radius: 1; color: theme.quiet }
        Copy {
            visible: field.text !== ""
            anchors.right: parent.right
            anchors.rightMargin: 13
            anchors.verticalCenter: parent.verticalCenter
            text: "×"
            font.pixelSize: 18
            color: theme.quiet
            TapHandler { onTapped: { field.clear(); finder.changed() } }
            HoverHandler { cursorShape: Qt.PointingHandCursor }
        }
    }
    Flickable {
        x: field.width + 14
        width: parent.width - x
        height: parent.height
        contentWidth: chips.width
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        Row {
            id: chips
            spacing: 8
            Chip {
                objectName: "waiting"
                text: "Needs you"
                count: finder.tasks.filter(task => task.tone === 0).length
                checked: finder.waiting
                onClicked: { finder.waiting = !finder.waiting; finder.changed() }
            }
            Rectangle { width: 1; height: 18; y: 8; color: theme.line }
            Repeater {
                model: finder.projects
                Chip {
                    required property string modelData
                    objectName: "chip " + modelData
                    text: modelData
                    count: finder.tasks.filter(task => task.project === modelData).length
                    checked: finder.scope === modelData
                    onClicked: { finder.project = checked ? "" : modelData; finder.changed() }
                }
            }
        }
    }
}
