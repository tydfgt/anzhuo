import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

Rectangle {
    property string name: ""
    property bool online: false
    property int count: -1

    color: "#111827"
    radius: 6
    border.color: online ? "#004d40" : "#1a1a2e"
    border.width: 1
    Layout.fillWidth: true
    height: 52

    Row {
        anchors.centerIn: parent
        spacing: 6

        Rectangle {
            width: 8; height: 8; radius: 4
            color: online ? "#00ff88" : "#455a64"
            anchors.verticalCenter: parent.verticalCenter
        }

        Label {
            text: name
            font.pixelSize: 12
            color: online ? "#e0e0e0" : "#455a64"
            anchors.verticalCenter: parent.verticalCenter
        }

        Label {
            text: count >= 0 ? ("×" + count) : ""
            font.pixelSize: 10
            color: "#546e7a"
            font.family: "monospace"
            anchors.verticalCenter: parent.verticalCenter
            visible: count >= 0
        }
    }
}
