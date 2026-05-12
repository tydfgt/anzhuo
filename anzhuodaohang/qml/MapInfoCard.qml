import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

Rectangle {
    property string title: ""
    property string value: ""

    color: "#111827"
    radius: 8
    border.color: "#1e3a5f"
    border.width: 1
    height: 64
    Layout.fillWidth: true

    Column {
        anchors.centerIn: parent
        spacing: 4

        Label {
            text: title
            font.pixelSize: 10
            color: "#546e7a"
            font.letterSpacing: 1
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Label {
            text: value
            font.pixelSize: 16
            color: "#00e5ff"
            font.bold: true
            font.family: "monospace"
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }
}
