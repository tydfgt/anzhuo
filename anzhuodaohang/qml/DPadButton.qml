import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15

Button {
    width: 80
    height: 80

    Material.background: "#111d2e"
    Material.foreground: "#00e5ff"

    font.pixelSize: 28
    font.bold: true

    contentItem: Text {
        text: parent.text
        font: parent.font
        color: parent.pressed ? "#ffffff" : "#00e5ff"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 12
        color: parent.pressed ? "#003344" : "#0d1926"
        border.color: parent.pressed ? "#00e5ff" : "#1a3050"
        border.width: parent.pressed ? 2 : 1

        // Glow effect on press
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "transparent"
            border.color: "#00e5ff"
            border.width: 1
            opacity: parent.parent.pressed ? 0.4 : 0.0
            visible: parent.parent.pressed
        }
    }
}
