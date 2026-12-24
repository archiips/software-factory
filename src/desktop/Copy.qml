import QtQuick

Text {
    property bool hero: false
    property bool title: false
    property bool code: false
    Theme { id: theme }
    textFormat: Text.PlainText
    color: theme.ink
    font.family: code ? "Menlo" : (hero || title) && Qt.fontFamilies().includes("Pally") ? "Pally" : "Mali"
    font.pixelSize: hero ? 40 : title ? 23 : code ? 12 : 14
    font.weight: hero || title ? Font.Bold : Font.Normal
    font.letterSpacing: hero ? -0.8 : title ? -0.3 : 0
    lineHeight: wrapMode === Text.NoWrap ? 1 : title ? 1.05 : 1.15
}
