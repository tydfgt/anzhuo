import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

ApplicationWindow {
    id: root
    visible: true
    width: 1080
    height: 2160
    title: "粤水电履带机器人"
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

            // Audio shout button
            CyberButton {
                text: "喊话"
                Layout.preferredHeight: 28
                Layout.preferredWidth: 56
                highlighted: audioStreamer.streaming
                onClicked: shoutDialog.open()
            }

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

        // ===== Page 2: Task Chain =====
        Page {
            background: Rectangle { color: "#0a0e1a" }

            TaskChainPage {
                anchors.fill: parent
            }
        }

        // ===== Page 2: Joystick Control =====
        Page {
            background: Rectangle { color: "#0a0e1a" }
            JoystickControl { anchors.fill: parent }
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
        TabButton { text: "⧉ 任务"; font.pixelSize: 11 }
        TabButton { text: "◎ 摇杆"; font.pixelSize: 11 }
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

    // ── Shout Dialog ──
    Dialog {
        id: shoutDialog
        title: "喊话"
        modal: true
        anchors.centerIn: parent
        Material.accent: Material.Cyan
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        onClosed: {
            if (audioStreamer.streaming) audioStreamer.stop()
        }

        ColumnLayout {
            spacing: 16
            width: 360

            // Status
            Label {
                text: audioStreamer.streaming ? "正在喊话..." : "按下按钮开始喊话"
                font.pixelSize: 14
                color: audioStreamer.streaming ? "#76ff03" : "#546e7a"
                Layout.alignment: Qt.AlignHCenter
            }

            // Big push-to-talk button
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                width: 120; height: 120
                radius: 60
                color: shoutArea.pressed ? "#00e5ff" : (audioStreamer.streaming ? "#004d40" : "#1a2a4a")
                border.color: audioStreamer.streaming ? "#00e5ff" : "#2a4a6a"
                border.width: 2

                Label {
                    anchors.centerIn: parent
                    text: audioStreamer.streaming ? "喊话中" : "按住喊话"
                    font.pixelSize: 14
                    font.bold: true
                    color: shoutArea.pressed ? "#0a0e1a" : "#00e5ff"
                }

                // Pulse animation while streaming
                SequentialAnimation on border.width {
                    running: audioStreamer.streaming
                    loops: Animation.Infinite
                    NumberAnimation { to: 4; duration: 500 }
                    NumberAnimation { to: 1; duration: 500 }
                }

                MultiPointTouchArea {
                    id: shoutArea
                    anchors.fill: parent
                    onPressed: {
                        piAPI.selectAudioDevice("plughw:3,0")
                        audioStreamer.start()
                    }
                    onReleased: {
                        audioStreamer.stop()
                    }
                }
            }

            // Volume
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label { text: "音量:"; font.pixelSize: 11; color: "#546e7a" }

                Slider {
                    id: volumeSlider
                    Layout.fillWidth: true
                    from: 0.0; to: 1.0; value: 0.8
                    stepSize: 0.1
                    Material.accent: Material.Cyan
                    onValueChanged: piAPI.setAudioVolume(value)
                }

                Label {
                    text: (volumeSlider.value * 100).toFixed(0) + "%"
                    font.pixelSize: 10; color: "#80cbc4"
                    font.family: "monospace"
                    Layout.preferredWidth: 36
                }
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
