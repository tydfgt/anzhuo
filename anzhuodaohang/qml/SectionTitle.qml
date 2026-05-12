import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

Label {
    id: sectionLabel
    property string sectionText: ""
    color: "#546e7a"
    font.pixelSize: 12
    font.bold: true
    font.letterSpacing: 2
    text: sectionText
    Layout.fillWidth: true
    topPadding: 4
    bottomPadding: 2
}
