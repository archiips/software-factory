import QtQuick
import QtQuick.Controls.Basic

ScrollView {
    id: box
    property alias text: area.text
    property alias placeholderText: area.placeholderText
    property int most: 1000
    property bool sends: false
    readonly property bool writing: area.activeFocus
    signal pasting(event: KeyEvent)
    signal edited
    signal submitted
    function rewind(): void {
        area.cursorPosition = 0
        flick.contentY = 0
    }
    readonly property Flickable flick: contentItem as Flickable
    function write(): void {
        area.forceActiveFocus()
    }
    implicitHeight: Math.max(62, Math.min(134, area.contentHeight + 18))
    clip: true
    Theme { id: theme }
    background: Rectangle {
        radius: 12
        color: theme.page
        border.width: area.activeFocus ? 2 : 1
        border.color: area.activeFocus ? theme.focusRing : theme.line
    }
    TextArea {
        id: area
        leftPadding: 14
        rightPadding: 14
        topPadding: 9
        bottomPadding: 9
        wrapMode: TextArea.Wrap
        textFormat: TextEdit.PlainText
        placeholderTextColor: theme.quiet
        color: theme.ink
        selectionColor: theme.focusRing
        selectedTextColor: theme.panel
        font.family: "Mali"
        font.pixelSize: 14
        activeFocusOnTab: true
        KeyNavigation.priority: KeyNavigation.BeforeItem
        Accessible.name: placeholderText
        Keys.onTabPressed: nextItemInFocusChain(true).forceActiveFocus(Qt.TabFocusReason)
        Keys.onBacktabPressed: nextItemInFocusChain(false).forceActiveFocus(Qt.BacktabFocusReason)
        Keys.onPressed: event => {
            if (event.matches(StandardKey.Paste))
                box.pasting(event)
            if (event.accepted)
                return
            if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && (box.sends ? !(event.modifiers & Qt.ShiftModifier) : event.modifiers & Qt.ControlModifier)) {
                box.submitted()
                event.accepted = true
            }
        }
        onTextChanged: {
            if (length > box.most)
                remove(box.most, length)
            box.edited()
        }
        background: null
    }
}
