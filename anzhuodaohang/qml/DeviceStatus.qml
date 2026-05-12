import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

ColumnLayout {
    spacing: 8

    Label {
        text: "— 设备状态 —"
        color: "#00e5ff"
        font.pixelSize: 16
        font.letterSpacing: 3
        Layout.alignment: Qt.AlignHCenter
    }

    // Connection bar
    Rectangle {
        Layout.fillWidth: true
        height: 48
        color: "#111827"
        radius: 8
        border.color: robotAPI.connected ? "#00ff88" : "#1e3a5f"
        border.width: 1

        RowLayout {
            anchors.fill: parent
            anchors.margins: 12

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
                text: robotAPI.connected ? "已连接" : "未连接"
                color: robotAPI.connected ? "#00ff88" : "#607d8b"
                font.pixelSize: 14
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            Label {
                text: robotAPI.connected ? robotAPI.mapName : ""
                color: "#00e5ff"
                font.pixelSize: 12
                font.family: "monospace"
                visible: robotAPI.connected
            }

            CyberButton {
                text: robotAPI.connected ? "断开" : "连接"
                Layout.preferredHeight: 32
                onClicked: {
                    if (robotAPI.connected) robotAPI.logout();
                    else robotAPI.login();
                }
            }
        }
    }

    // Error bar
    Rectangle {
        Layout.fillWidth: true
        height: 36
        color: "#1a0a0a"
        radius: 6
        border.color: "#3a1a1a"
        visible: robotAPI.lastError !== ""

        Label {
            anchors.centerIn: parent
            text: robotAPI.lastError
            color: "#ff6b6b"
            font.pixelSize: 11
            font.family: "monospace"
            elide: Text.ElideRight
            width: parent.width - 20
            horizontalAlignment: Text.AlignHCenter
        }
    }

    // Position & Orientation
    SectionTitle { sectionText: "定位" }

    GridLayout {
        Layout.fillWidth: true
        columns: 3
        rowSpacing: 6
        columnSpacing: 6

        StatusCard { title: "X"; value: robotAPI.worldX.toFixed(3); unit: "m"; highlight: true }
        StatusCard { title: "Y"; value: robotAPI.worldY.toFixed(3); unit: "m"; highlight: true }
        StatusCard { title: "θ"; value: (robotAPI.theta * 180 / Math.PI).toFixed(1); unit: "°"; highlight: true }
    }

    // GPS
    SectionTitle { sectionText: "GPS" }

    GridLayout {
        Layout.fillWidth: true
        columns: 3
        rowSpacing: 6
        columnSpacing: 6

        StatusCard { title: "纬度"; value: robotAPI.gpsLatitude.toFixed(6); unit: "°" }
        StatusCard { title: "经度"; value: robotAPI.gpsLongitude.toFixed(6); unit: "°" }
        StatusCard { title: "海拔"; value: robotAPI.gpsAltitude.toFixed(1); unit: "m" }
        StatusCard { title: "航向"; value: (robotAPI.gpsYaw * 180 / Math.PI).toFixed(1); unit: "°" }
        StatusCard {
            title: "定位状态"
            value: {
                switch (robotAPI.gpsStatus) {
                case -1: return "无信号";
                case 0: return "未定位";
                case 1: return "单点";
                case 2: return "差分";
                default: return robotAPI.gpsStatus;
                }
            }
            valueColor: robotAPI.gpsStatus > 0 ? "#00ff88" : "#ff6b6b"
        }
        StatusCard {
            title: "卫星数"
            value: robotAPI.gpsService
        }
    }

    // Sensors
    SectionTitle { sectionText: "传感器" }

    GridLayout {
        Layout.fillWidth: true
        columns: 4
        rowSpacing: 6
        columnSpacing: 6

        SensorCard { name: "LiDAR"; online: robotAPI.lidar; count: robotAPI.lidarNum }
        SensorCard { name: "IMU"; online: robotAPI.imu }
        SensorCard { name: "ODOM"; online: robotAPI.odom }
        SensorCard { name: "GPS"; online: robotAPI.gps; count: robotAPI.gpsNum }
        SensorCard { name: "超声波"; online: robotAPI.ultrasonic > 0; count: robotAPI.ultrasonicNum }
        SensorCard { name: "相机"; online: robotAPI.cameraNum > 0; count: robotAPI.cameraNum }
        SensorCard { name: "防撞"; online: robotAPI.anticollision > 0 }
        SensorCard { name: "IO"; online: robotAPI.io > 0 }
    }

    // System status
    SectionTitle { sectionText: "系统" }

    GridLayout {
        Layout.fillWidth: true
        columns: 3
        rowSpacing: 6
        columnSpacing: 6

        StatusCard {
            title: "工作状态"
            value: {
                switch (robotAPI.currentWorking) {
                case 0: return "空闲";
                case 1: return "建图";
                case 2: return "定位";
                case 3: return "导航";
                default: return robotAPI.currentWorking;
                }
            }
        }
        StatusCard {
            title: "急停"
            value: robotAPI.emergencyStop ? "触发" : "正常"
            valueColor: robotAPI.emergencyStop ? "#ff3366" : "#00ff88"
        }
        StatusCard {
            title: "充电"
            value: robotAPI.charge ? "充电中" : "未充电"
            valueColor: robotAPI.charge ? "#76ff03" : "#607d8b"
        }
        StatusCard {
            title: "错误码"
            value: robotAPI.error
            valueColor: robotAPI.error > 0 ? "#ff3366" : "#00ff88"
        }
        StatusCard {
            title: "超声障碍"
            value: robotAPI.ultrasonicGetObs
            valueColor: robotAPI.ultrasonicGetObs > 0 ? "#ff6d00" : "#607d8b"
        }
        StatusCard {
            title: "回充结果"
            value: robotAPI.rechargeRes
        }
        StatusCard {
            title: "地图"
            value: robotAPI.mapName || "—"
        }
        StatusCard {
            title: "扩展扫图"
            value: robotAPI.mapScanEx ? "开" : "关"
        }
        StatusCard {
            title: "类型"
            value: robotAPI.type
        }
    }

    Item { Layout.fillHeight: true }
}
