import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

Rectangle {
    property string label: ""
    property string value: ""
    property string icon: ""

    color: "#111827"
    radius: 8
    border.color: "#1e3a5f"
    border.width: 1
    height: 56
    Layout.fillWidth: true

    Column {
        anchors.centerIn: parent
        spacing: 2

        Label {
            text: icon + " " + label
            font.pixelSize: 9
            color: "#546e7a"
            font.letterSpacing: 1
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Label {
            text: value
            font.pixelSize: 14
            color: "#00e5ff"
            font.bold: true
            font.family: "monospace"
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }
}
