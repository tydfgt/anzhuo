import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

Rectangle {
    property string title: ""
    property string value: ""
    property string unit: ""
    property bool highlight: false
    property color valueColor: "#00e5ff"

    color: "#111827"
    radius: 8
    border.color: highlight ? "#004d5a" : "#1e3a5f"
    border.width: 1
    Layout.fillWidth: true
    height: 64

    Column {
        anchors.centerIn: parent
        spacing: 2

        Label {
            text: title
            font.pixelSize: 9
            color: "#546e7a"
            font.letterSpacing: 1
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            Label {
                text: value
                font.pixelSize: 15
                font.bold: true
                color: valueColor
                font.family: "monospace"
            }
            Label {
                text: unit
                font.pixelSize: 9
                color: "#546e7a"
                anchors.baseline: parent.baseline
                visible: unit !== ""
            }
        }
    }
}
