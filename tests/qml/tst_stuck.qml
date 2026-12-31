import QtQuick
import QtTest
import "../../src/desktop"

Item {
    width: 520
    height: 400
    Component { id: screen; Stuck { shelf: 1; folder: "" } }
    TestCase {
        name: "Stuck"
        when: windowShown
        function test_saysWhatHappened_data() {
            return [
                { tag: "newer", shelf: 1, says: "newer Software Factory", files: "Show my files" },
                { tag: "damaged", shelf: 2, says: "damaged", files: "Show my files" },
                { tag: "no room", shelf: 3, says: "Free up some space", files: "Show my files" },
                { tag: "unfinished", shelf: 4, says: "safe in a copy", files: "Show the copy" }
            ]
        }
        function test_saysWhatHappened(row) {
            const page = createTemporaryObject(screen, null, { shelf: row.shelf, width: 460, height: 380 })
            tryVerify(() => page.contentItem.width === 460)
            const reason = findChild(page, "reason")
            verify(reason.text.includes(row.says), reason.text)
            compare(findChild(page, "files").text, row.files)
            const quit = findChild(page, "quit")
            verify(quit.focus)
            tryVerify(() => reason.height > 0 && quit.mapToItem(null, 0, quit.height).y <= 380)
            verify(findChild(page, "headline").mapToItem(null, 0, 0).y >= 0)
        }
    }
}
