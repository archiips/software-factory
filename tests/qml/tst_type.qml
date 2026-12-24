import QtQuick
import QtTest
import "../../src/desktop"

Item {
    Copy { id: body; text: "Body" }
    Copy { id: title; title: true; text: "Title" }
    Copy { id: hero; hero: true; text: "Hero" }
    Copy { id: code; code: true; text: "/usr/bin/touch" }
    TestCase {
        name: "Typography"
        function test_families() {
            verify(Qt.fontFamilies().includes("Mali"))
            compare(body.font.family, "Mali")
            let headline = Qt.fontFamilies().includes("Pally") ? "Pally" : "Mali"
            compare(title.font.family, headline)
            compare(hero.font.family, headline)
            compare(code.font.family, "Menlo")
        }
    }
}
