import QtQuick

Flickable {
    id: scroller
    readonly property Item lit: Window.activeFocusItem
    function holds(item: Item): bool {
        for (let at = item; at; at = at.parent)
            if (at === contentItem)
                return true
        return false
    }
    function reveal(item: Item): void {
        const top = item.mapToItem(contentItem, 0, 0).y
        const most = Math.max(0, contentHeight - height)
        if (top < contentY + 8)
            contentY = Math.max(0, top - 8)
        else if (top + item.height > contentY + height - 8)
            contentY = Math.min(most, top + item.height - height + 8)
    }
    onLitChanged: if (lit && holds(lit)) reveal(lit)
    clip: true
    boundsBehavior: Flickable.StopAtBounds
}
