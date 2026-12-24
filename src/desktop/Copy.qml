import QtQuick

Text {
    property bool title: false
    Theme { id: theme }
    textFormat: Text.PlainText
    color: theme.ink
    font.pixelSize: title ? 22 : 14
    font.weight: title ? Font.Medium : Font.Normal
    font.letterSpacing: title ? -0.5 : 0
    lineHeight: wrapMode === Text.NoWrap ? 1 : title ? 1.05 : 1.2
}
