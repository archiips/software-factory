import QtQuick

Item {
    width: 1024
    height: 1024
    Rectangle {
        anchors.centerIn: parent
        width: 824
        height: 824
        radius: 185
        gradient: Gradient {
            GradientStop { position: 0; color: "#eef3fa" }
            GradientStop { position: 1; color: "#cfdbea" }
        }
        Image {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: -44
            width: 710
            height: 710
            mipmap: true
            source: "../../src/desktop/art/studio/0.png"
            sourceClipRect: Qt.rect(90, 20, 560, 560)
        }
    }
}
