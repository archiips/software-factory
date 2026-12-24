import QtQuick

Item {
    readonly property var host: Window.window
    readonly property bool dark: host?.darkMode ?? false
    readonly property color ink: dark ? "#f6f6fc" : "#171a20"
    readonly property color quiet: dark ? "#b3b6c3" : "#5c5e62"
    readonly property color line: dark ? "#40414b" : "#dcdfe4"
    readonly property color panel: dark ? "#262830" : "#ffffff"
    readonly property color page: dark ? "#1c1d25" : "#faf9f7"
    readonly property color floor: dark ? "#191a21" : "#e4e9f0"
    readonly property color picked: dark ? "#3a3e4b" : "#e4e9f0"
    readonly property color focusRing: dark ? "#90affe" : "#3e6ae1"
    readonly property color attention: dark ? "#ffc573" : "#8a5200"
    readonly property color attentionTint: dark ? "#493727" : "#ffefd3"
    readonly property color dangerTint: dark ? "#47262d" : "#fde8ea"
    readonly property color veil: dark ? "#a014151b" : "#80f3f2f0"
    readonly property color danger: dark ? "#ff8996" : "#b3283a"
    readonly property var shells: ["#ffb340", "#35c08b", "#7c8cf8", "#f0566a", "#8fa3ba", "#58b7ea"]
}
