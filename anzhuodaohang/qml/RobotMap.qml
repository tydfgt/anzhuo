import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15
import QtLocation 6.8
import QtPositioning 6.8

Item {
    id: root

    // Default: Guangzhou center
    readonly property double defaultLat: 23.1291
    readonly property double defaultLon: 113.2644
    readonly property bool hasFix: robotAPI.gpsStatus >= 0 && (Math.abs(robotAPI.gpsLatitude) > 0.0001 || Math.abs(robotAPI.gpsLongitude) > 0.0001)

    Plugin {
        id: mapPlugin
        name: "osm"
        // Use local provider list (offline fallback) via qrc resource
        PluginParameter { name: "osm.mapping.providersrepository.address"; value: "qrc:/osm_providers.json" }
        PluginParameter { name: "osm.mapping.highdpi_tiles"; value: false }
        // Offline cache: 200MB disk
        PluginParameter { name: "osm.mapping.cache.disk.size"; value: "209715200" }
        PluginParameter { name: "osm.mapping.cache.memory.size"; value: "16777216" }
    }

    Map {
        id: map
        anchors.fill: parent
        plugin: mapPlugin
        center: QtPositioning.coordinate(
            hasFix ? robotAPI.gpsLatitude : defaultLat,
            hasFix ? robotAPI.gpsLongitude : defaultLon)
        zoomLevel: 16
        activeMapType: map.supportedMapTypes.length > 0 ? map.supportedMapTypes[0] : null

        // Robot position marker
        MapQuickItem {
            id: robotMarker
            coordinate: QtPositioning.coordinate(
                hasFix ? robotAPI.gpsLatitude : defaultLat,
                hasFix ? robotAPI.gpsLongitude : defaultLon)
            anchorPoint.x: markerIcon.width / 2
            anchorPoint.y: markerIcon.height / 2

            sourceItem: Item {
                id: markerIcon
                width: 40
                height: 40

                // Glow
                Rectangle {
                    anchors.centerIn: parent
                    width: 32; height: 32; radius: 16
                    color: "transparent"
                    border.color: "#00e5ff"
                    border.width: 2
                    opacity: 0.5
                    SequentialAnimation on opacity {
                        loops: Animation.Infinite
                        NumberAnimation { to: 0.15; duration: 1000 }
                        NumberAnimation { to: 0.5; duration: 1000 }
                    }
                }

                // Core dot
                Rectangle {
                    anchors.centerIn: parent
                    width: 16; height: 16; radius: 8
                    color: "#00e5ff"
                    border.color: "#ffffff"
                    border.width: 2
                }

                // Direction arrow
                Canvas {
                    anchors.centerIn: parent
                    width: 40; height: 40
                    onPaint: {
                        var ctx = getContext('2d');
                        ctx.clearRect(0, 0, width, height);
                        var yaw = robotAPI.gpsYaw;
                        ctx.save();
                        ctx.translate(20, 20);
                        ctx.rotate(-yaw);
                        ctx.beginPath();
                        ctx.moveTo(0, -16);
                        ctx.lineTo(-5, -6);
                        ctx.lineTo(5, -6);
                        ctx.closePath();
                        ctx.fillStyle = "#00e5ff";
                        ctx.fill();
                        ctx.restore();
                    }
                    Timer {
                        interval: 500
                        running: robotAPI.connected
                        repeat: true
                        onTriggered: parent.requestPaint()
                    }
                }
            }
        }

        // Track line (history path)
        MapPolyline {
            id: trackLine
            line.width: 3
            line.color: "#00e5ff"
        }

        // Auto-center on robot position
        Connections {
            target: robotAPI
            function onGpsUpdated() {
                if (hasFix && followSwitch.checked) {
                    map.center = QtPositioning.coordinate(robotAPI.gpsLatitude, robotAPI.gpsLongitude);
                }
                // Add point to track
                if (hasFix) {
                    trackLine.addCoordinate(QtPositioning.coordinate(robotAPI.gpsLatitude, robotAPI.gpsLongitude));
                    if (trackLine.pathLength > 500) {
                        trackLine.replaceCoordinate(0, QtPositioning.coordinate(robotAPI.gpsLatitude, robotAPI.gpsLongitude));
                    }
                }
            }
        }
    }

    // Overlay controls
    ColumnLayout {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 8

        // GPS fix indicator
        Rectangle {
            Layout.alignment: Qt.AlignRight
            width: gpsInfoRow.width + 16
            height: gpsInfoRow.height + 10
            color: "#cc0a0e1a"
            radius: 6

            RowLayout {
                id: gpsInfoRow
                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 8; height: 8; radius: 4
                    color: hasFix ? "#00ff88" : "#ff3366"
                }

                Label {
                    text: hasFix ? "GPS " + robotAPI.gpsLatitude.toFixed(5) + ", " + robotAPI.gpsLongitude.toFixed(5)
                                : "GPS 无信号"
                    font.pixelSize: 11
                    color: hasFix ? "#e0e0e0" : "#ff6b6b"
                    font.family: "monospace"
                }
            }
        }

        // Yaw
        Rectangle {
            Layout.alignment: Qt.AlignRight
            width: yawLabel.width + 16
            height: yawLabel.height + 10
            color: "#cc0a0e1a"
            radius: 6

            Label {
                id: yawLabel
                anchors.centerIn: parent
                text: "航向 " + (robotAPI.gpsYaw * 180 / Math.PI).toFixed(1) + "°"
                font.pixelSize: 11
                color: "#80cbc4"
                font.family: "monospace"
            }
        }

        // Altitude
        Rectangle {
            Layout.alignment: Qt.AlignRight
            visible: hasFix && robotAPI.gpsAltitude !== 0
            width: altLabel.width + 16
            height: altLabel.height + 10
            color: "#cc0a0e1a"
            radius: 6

            Label {
                id: altLabel
                anchors.centerIn: parent
                text: "海拔 " + robotAPI.gpsAltitude.toFixed(1) + "m"
                font.pixelSize: 11
                color: "#80cbc4"
                font.family: "monospace"
            }
        }
    }

    // Bottom controls
    RowLayout {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.margins: 12
        spacing: 8

        CyberButton {
            text: "+"
            Layout.preferredWidth: 48
            Layout.preferredHeight: 40
            onClicked: map.zoomLevel = Math.min(map.maximumZoomLevel, map.zoomLevel + 1)
        }
        CyberButton {
            text: "—"
            Layout.preferredWidth: 48
            Layout.preferredHeight: 40
            onClicked: map.zoomLevel = Math.max(map.minimumZoomLevel, map.zoomLevel - 1)
        }

        Switch {
            id: followSwitch
            checked: true
            Material.accent: Material.Cyan
        }
        Label {
            text: "跟随"
            color: "#b0bec5"
            font.pixelSize: 12
        }

        CyberButton {
            text: "清除轨迹"
            Layout.preferredHeight: 40
            onClicked: trackLine.reset()
        }
    }
}
