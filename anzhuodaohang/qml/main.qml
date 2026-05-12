import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

ApplicationWindow {
    id: root
    visible: true
    width: 1080
    height: 2160
    title: "AGV Navigator"
    Material.theme: Material.Dark
    Material.primary: Material.Cyan
    Material.accent: Material.LightBlue
    Material.background: "#0a0e1a"

    background: Rectangle {
        color: "#0a0e1a"
        // Scan line effect
        Canvas {
            anchors.fill: parent
            onPaint: {
                var ctx = getContext('2d');
                ctx.clearRect(0, 0, width, height);
                for (var y = 0; y < height; y += 3) {
                    ctx.fillStyle = "rgba(0, 255, 200, 0.015)";
                    ctx.fillRect(0, y, width, 1);
                }
            }
            Component.onCompleted: requestPaint()
        }
    }

    header: ToolBar {
        Material.background: "#0d1424"
        Material.elevation: 0

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16

            Rectangle {
                width: 10; height: 10; radius: 5
                color: robotAPI.connected ? "#00ff88" : "#ff3366"
                SequentialAnimation on opacity {
                    running: robotAPI.connected
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.3; duration: 800 }
                    NumberAnimation { to: 1.0; duration: 800 }
                }
            }

            Label {
                text: "AGV NAVIGATOR"
                font.pixelSize: 20
                font.bold: true
                font.letterSpacing: 4
                color: "#00e5ff"
                Layout.leftMargin: 8
            }

            Item { Layout.fillWidth: true }

            // GPS coordinates
            Label {
                text: {
                    var hasGps = robotAPI.gpsStatus >= 0 && (Math.abs(robotAPI.gpsLatitude) > 0.0001 || Math.abs(robotAPI.gpsLongitude) > 0.0001)
                    if (hasGps) return "📍 " + robotAPI.gpsLatitude.toFixed(5) + " " + robotAPI.gpsLongitude.toFixed(5)
                    return "📍 --"
                }
                font.pixelSize: 11
                color: "#80cbc4"
                font.family: "monospace"
            }

            Label {
                text: agvController.status
                font.pixelSize: 13
                color: "#80cbc4"
                font.letterSpacing: 1
            }

            Label {
                text: robotAPI.connected ? ("BAT " + robotAPI.batteryPercentage.toFixed(0) + "%") : "BAT --"
                font.pixelSize: 12
                color: robotAPI.batteryPercentage > 20 ? "#76ff03" : "#ff3366"
                font.family: "monospace"
            }
        }
    }

    SwipeView {
        id: swipeView
        anchors.fill: parent
        currentIndex: tabBar.currentIndex

        // ===== Page 1: Real Map =====
        Page {
            background: Rectangle { color: "#0a0e1a" }

            RobotMap {
                anchors.fill: parent
            }
        }

        // ===== Page 2: Grid Map View =====
        Page {
            background: Rectangle { color: "#0a0e1a" }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                // Status bar
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 16

                    InfoCard { label: "位置"; value: agvController.row + "," + agvController.col; icon: "◎" }
                    InfoCard { label: "航向"; value: agvController.heading.toFixed(0) + "°"; icon: "⊕" }
                    InfoCard { label: "速度"; value: agvController.speed.toFixed(1) + "m/s"; icon: "▸" }
                    InfoCard { label: "算法"; value: navEngine.algorithm; icon: "⚡" }
                }

                // Map grid
                MapView {
                    id: mapView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 300
                }

                // Map control buttons
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    CyberButton {
                        text: "加载地图"
                        Layout.fillWidth: true
                        onClicked: mapModel.generateDemoMap()
                    }
                    CyberButton {
                        text: "清除"
                        Layout.fillWidth: true
                        onClicked: mapModel.clearMap()
                    }
                    CyberButton {
                        text: "设目标点"
                        Layout.fillWidth: true
                        highlighted: true
                        onClicked: mapView.targetMode = !mapView.targetMode
                        Material.accent: mapView.targetMode ? Material.Orange : Material.Cyan
                    }
                }
            }
        }

        // ===== Page 2: Navigation =====
        Page {
            background: Rectangle { color: "#0a0e1a" }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Label {
                    text: "— 导航控制 —"
                    color: "#00e5ff"
                    font.pixelSize: 16
                    font.letterSpacing: 3
                    Layout.alignment: Qt.AlignHCenter
                }

                // Target info
                Rectangle {
                    Layout.fillWidth: true
                    height: 60
                    color: "#111827"
                    radius: 8
                    border.color: "#1e3a5f"
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 12

                        Label {
                            text: "目标点"
                            color: "#607d8b"
                            font.pixelSize: 13
                        }
                        Label {
                            text: "(" + navEngine.targetRow + ", " + navEngine.targetCol + ")"
                            color: "#00e5ff"
                            font.pixelSize: 18
                            font.bold: true
                            font.family: "monospace"
                        }
                        Item { Layout.fillWidth: true }
                        Rectangle {
                            width: 12; height: 12; radius: 6
                            color: navEngine.navigating ? "#00ff88" : "#455a64"
                            SequentialAnimation on opacity {
                                running: navEngine.navigating
                                loops: Animation.Infinite
                                NumberAnimation { to: 0.2; duration: 500 }
                                NumberAnimation { to: 1.0; duration: 500 }
                            }
                        }
                        Label {
                            text: navEngine.navigating ? "导航中" : "待命"
                            color: navEngine.navigating ? "#00ff88" : "#607d8b"
                            font.pixelSize: 13
                        }
                    }
                }

                // Algorithm selector
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Label { text: "算法:"; color: "#607d8b"; font.pixelSize: 13 }
                    CyberButton {
                        text: "A*"
                        highlighted: navEngine.algorithm === "A*"
                        onClicked: navEngine.setAlgorithm("A*")
                    }
                    CyberButton {
                        text: "BFS"
                        highlighted: navEngine.algorithm === "BFS"
                        onClicked: navEngine.setAlgorithm("BFS")
                    }
                }

                // D-pad control
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 260

                    Grid {
                        anchors.centerIn: parent
                        columns: 3
                        spacing: 8

                        Item { width: 80; height: 80 }
                        DPadButton { text: "▲"; onClicked: agvController.moveForward() }
                        Item { width: 80; height: 80 }

                        DPadButton { text: "◄"; onClicked: agvController.turnLeft() }
                        DPadButton {
                            text: "■"
                            Material.background: Material.Red
                            onClicked: agvController.emergencyStop()
                        }
                        DPadButton { text: "►"; onClicked: agvController.turnRight() }

                        Item { width: 80; height: 80 }
                        DPadButton { text: "▼"; onClicked: agvController.moveBackward() }
                        Item { width: 80; height: 80 }
                    }
                }

                // Start/Stop nav
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    CyberButton {
                        text: "开始导航"
                        Layout.fillWidth: true
                        highlighted: true
                        enabled: !navEngine.navigating && navEngine.targetRow >= 0
                        onClicked: {
                            var grid = [];
                            for (var i = 0; i < mapModel.rowCount(); i++)
                                grid.push(mapModel.data(mapModel.index(i), 257));
                            navEngine.startNavigation(grid, mapModel.rows, mapModel.cols,
                                                       agvController.row, agvController.col);
                        }
                    }
                    CyberButton {
                        text: "停止"
                        Layout.fillWidth: true
                        enabled: navEngine.navigating
                        onClicked: {
                            navEngine.stopNavigation();
                            agvController.emergencyStop();
                        }
                    }
                }
            }
        }

        // ===== Page 3: Device Status =====
        Page {
            background: Rectangle { color: "#0a0e1a" }

            Flickable {
                anchors.fill: parent
                contentHeight: deviceCol.implicitHeight + 24
                flickableDirection: Flickable.VerticalFlick
                clip: true

                ColumnLayout {
                    id: deviceCol
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    DeviceStatus {}
                }
            }
        }

        // ===== Page 4: Mapping =====
        Page {
            background: Rectangle { color: "#0a0e1a" }
            MappingPage {
                anchors.fill: parent
            }
        }

        // ===== Page 5: Map Editor =====
        Page {
            background: Rectangle { color: "#0a0e1a" }
            MapEditor {
                anchors.fill: parent
            }
        }
    }

    footer: TabBar {
        id: tabBar
        Material.background: "#0d1424"
        Material.accent: Material.Cyan
        currentIndex: swipeView.currentIndex

        TabButton { text: "⊕ 卫图"; font.pixelSize: 11 }
        TabButton { text: "◎ 栅图"; font.pixelSize: 11 }
        TabButton { text: "⊕ 导航"; font.pixelSize: 11 }
        TabButton { text: "◈ 设备"; font.pixelSize: 11 }
        TabButton { text: "◉ 建图"; font.pixelSize: 11 }
        TabButton { text: "◇ 编辑"; font.pixelSize: 11 }
    }

    // Connection dialog on first show
    Component.onCompleted: {
        if (!robotAPI.connected) connectDialog.open();
    }

    Dialog {
        id: connectDialog
        title: "AGV 连接"
        modal: true
        anchors.centerIn: parent
        Material.accent: Material.Cyan
        closePolicy: Popup.NoAutoClose

        ColumnLayout {
            spacing: 12

            Label {
                text: "服务器: " + robotAPI.baseUrl
                color: "#b0bec5"
                font.pixelSize: 11
                font.family: "monospace"
            }

            Label {
                id: loginErrorLabel
                visible: text.length > 0
                text: ""
                color: "#ff6680"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            RowLayout {
                spacing: 8
                CyberButton {
                    text: "连接机器人"
                    highlighted: true
                    onClicked: {
                        loginErrorLabel.text = "连接中...";
                        robotAPI.login();
                    }
                }
            }
        }

        Connections {
            target: robotAPI
            function onLoginSuccess() {
                loginErrorLabel.text = "";
                connectDialog.close();
            }
            function onLoginFailed(reason) {
                loginErrorLabel.text = reason;
            }
        }
    }

    // Snackbar for command results
    Rectangle {
        id: snackbar
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 60
        anchors.horizontalCenter: parent.horizontalCenter
        width: snackbarLabel.width + 32
        height: snackbarLabel.height + 16
        radius: 8
        color: snackbarSuccess ? "#cc002211" : "#cc330011"
        visible: false
        z: 100

        property bool snackbarSuccess: false

        Label {
            id: snackbarLabel
            anchors.centerIn: parent
            font.pixelSize: 12
            font.family: "monospace"
            color: snackbar.snackbarSuccess ? "#00ff88" : "#ff6680"
        }

        Timer {
            id: snackbarTimer
            interval: 3000
            onTriggered: snackbar.visible = false
        }

        function show(success, msg) {
            snackbarSuccess = success;
            snackbarLabel.text = (success ? "✓ " : "✗ ") + msg;
            snackbar.visible = true;
            snackbarTimer.restart();
        }
    }

    Connections {
        target: robotAPI
        function onCommandResult(cmd, success, msg) {
            snackbar.show(success, cmd + ": " + msg);
        }
    }
}
