import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15

Rectangle {
    id: mapRoot
    color: "#070b14"
    border.color: "#1a3a5c"
    border.width: 2
    radius: 4

    property bool targetMode: false

    GridView {
        id: gridView
        anchors.fill: parent
        anchors.margins: 4
        cellWidth: width / mapModel.cols
        cellHeight: height / mapModel.rows
        model: mapModel
        clip: true
        interactive: false

        delegate: Rectangle {
            width: gridView.cellWidth
            height: gridView.cellHeight
            color: {
                switch (cellType) {
                case 0: return "#0a1020";           // empty
                case 1: return "#1a2a4a";           // obstacle
                case 2: return "#004d40";           // path
                case 3: return "transparent";       // AGV (drawn separately)
                case 4: return "#ff6d00";           // target
                case 5: return "#0d3b2e";           // explored
                case 6: return "#1b5e20";           // frontier
                default: return "#0a1020";
                }
            }
            border.color: "#0d1a2e"
            border.width: 0.5

            // Obstacle marker
            Rectangle {
                visible: cellType === 1
                anchors.fill: parent
                anchors.margins: 2
                radius: 1
                color: "#2a4a7a"
                opacity: 0.7
            }

            // Target pulse
            Rectangle {
                visible: cellType === 4
                anchors.centerIn: parent
                width: parent.width * 0.5
                height: parent.height * 0.5
                radius: width / 2
                color: "#ff6d00"
                SequentialAnimation on scale {
                    running: cellType === 4
                    loops: Animation.Infinite
                    NumberAnimation { to: 1.5; duration: 600 }
                    NumberAnimation { to: 0.8; duration: 600 }
                }
                SequentialAnimation on opacity {
                    running: cellType === 4
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.3; duration: 600 }
                    NumberAnimation { to: 1.0; duration: 600 }
                }
            }

            // Path dot
            Rectangle {
                visible: cellType === 2
                anchors.centerIn: parent
                width: parent.width * 0.3
                height: parent.height * 0.3
                radius: width / 2
                color: "#00e5ff"
                opacity: 0.6
            }

            // AGV marker
            Canvas {
                visible: cellType === 3
                anchors.fill: parent
                onPaint: {
                    var ctx = getContext('2d');
                    var cx = width / 2, cy = height / 2;
                    var r = Math.min(width, height) * 0.35;

                    ctx.clearRect(0, 0, width, height);

                    // Glow
                    ctx.beginPath();
                    ctx.arc(cx, cy, r * 1.4, 0, 2 * Math.PI);
                    ctx.fillStyle = "rgba(0, 229, 255, 0.15)";
                    ctx.fill();

                    // Body
                    ctx.beginPath();
                    ctx.arc(cx, cy, r, 0, 2 * Math.PI);
                    ctx.fillStyle = "#00e5ff";
                    ctx.fill();

                    // Direction arrow
                    var angle = agvController.heading * Math.PI / 180;
                    ctx.beginPath();
                    ctx.moveTo(cx + r * 0.7 * Math.sin(angle), cy - r * 0.7 * Math.cos(angle));
                    ctx.lineTo(cx - r * 0.4 * Math.cos(angle), cy - r * 0.4 * Math.sin(angle));
                    ctx.lineTo(cx + r * 0.4 * Math.cos(angle), cy + r * 0.4 * Math.sin(angle));
                    ctx.closePath();
                    ctx.fillStyle = "#0a0e1a";
                    ctx.fill();
                }

                Connections {
                    target: agvController
                    function onHeadingChanged() { requestPaint() }
                    function onPositionChanged() { requestPaint() }
                }
            }

            // Click handler for target selection
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (mapRoot.targetMode && cellType !== 1 && cellType !== 3) {
                        // Clear old target
                        for (var i = 0; i < mapModel.rowCount(); i++) {
                            if (mapModel.data(mapModel.index(i), 257) === 4) {
                                mapModel.setCell(Math.floor(i / mapModel.cols), i % mapModel.cols, 0);
                            }
                        }
                        navEngine.setTarget(row, col);
                        mapModel.setCell(row, col, 4);
                        mapRoot.targetMode = false;
                    }
                }
            }
        }
    }

    // Coordinate overlay
    Row {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 2
        spacing: 0
        Repeater {
            model: mapModel.cols
            Label {
                width: gridView.cellWidth
                text: index % 5 === 0 ? index : ""
                font.pixelSize: 7
                color: "#2a4a6a"
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    // Target mode indicator
    Rectangle {
        visible: mapRoot.targetMode
        anchors.fill: parent
        color: "transparent"
        border.color: "#ff6d00"
        border.width: 3
        radius: 4

        Label {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 6
            text: "点击地图设置目标点"
            color: "#ff6d00"
            font.pixelSize: 12
            font.bold: true
        }

        SequentialAnimation on border.color {
            running: mapRoot.targetMode
            loops: Animation.Infinite
            ColorAnimation { to: "transparent"; duration: 500 }
            ColorAnimation { to: "#ff6d00"; duration: 500 }
        }
    }
}
