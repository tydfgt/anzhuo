import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15

Button {
    id: cyberBtn
    height: 44

    property bool cyberHighlighted: highlighted

    Material.background: cyberHighlighted ? "#004d5a" : "#111d2e"
    Material.foreground: cyberHighlighted ? "#00e5ff" : "#607d8b"
    Material.roundedScale: Material.SmallScale

    font.pixelSize: 13
    font.letterSpacing: 1

    contentItem: Text {
        text: cyberBtn.text
        font: cyberBtn.font
        color: cyberBtn.enabled ? (cyberBtn.pressed ? "#ffffff" :
               (cyberBtn.cyberHighlighted ? "#00e5ff" : "#80cbc4")) : "#37474f"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 6
        color: cyberBtn.pressed ? "#003344" :
               (cyberBtn.cyberHighlighted ? "#002a33" : "#0d1926")
        border.color: cyberBtn.cyberHighlighted ? "#00e5ff" : "#1a3050"
        border.width: cyberBtn.cyberHighlighted ? 2 : 1

        // Corner accents
        Rectangle {
            x: 0; y: 0; width: 8; height: 2
            color: cyberBtn.cyberHighlighted ? "#00e5ff" : "transparent"
        }
        Rectangle {
            x: 0; y: 0; width: 2; height: 8
            color: cyberBtn.cyberHighlighted ? "#00e5ff" : "transparent"
        }
        Rectangle {
            anchors.right: parent.right; anchors.top: parent.top
            width: 8; height: 2
            color: cyberBtn.cyberHighlighted ? "#00e5ff" : "transparent"
        }
        Rectangle {
            anchors.right: parent.right; anchors.top: parent.top
            width: 2; height: 8
            color: cyberBtn.cyberHighlighted ? "#00e5ff" : "transparent"
        }
    }
}
