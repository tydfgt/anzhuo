import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

Item {
    id: root

    property real joyX: 0
    property real joyY: 0
    property bool active: false
    property bool enabledMove: false
    property real maxLinear: 1.5   // m/s
    property real maxAngular: 2.14 // rad/s

    ColumnLayout {
        anchors.fill: parent; spacing: 0

        // ── Enable switch + limits ──
        Rectangle {
            Layout.fillWidth: true; height: 72
            color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                anchors.topMargin: 4; anchors.bottomMargin: 4; spacing: 2

                // Enable row
                RowLayout {
                    Layout.fillWidth: true; spacing: 10
                    Switch {
                        id: enableSwitch; checked: false
                        Material.accent: Material.Cyan
                        onCheckedChanged: {
                            enabledMove = checked
                            if (!checked) { active = false; joyX = 0; joyY = 0; robotAPI.stopMove() }
                        }
                    }
                    Label { text: enabledMove ? "🟢 已启用" : "🔴 已禁用"; font.pixelSize: 13; font.bold: true; color: enabledMove ? "#00ff88" : "#ff6b6b" }
                    Item { Layout.fillWidth: true }
                    Label { text: (enabledMove && active) ? "摇杆操控中..." : ""; font.pixelSize: 10; color: "#00e5ff" }
                }

                // Limits row
                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    Label { text: "限速:"; font.pixelSize: 10; color: "#546e7a" }
                    Label { text: "线速度 " + maxLinear.toFixed(2) + " m/s"; font.pixelSize: 9; font.family:"monospace"; color:"#80cbc4" }
                    Slider {
                        id: linearSlider; from:0.1; to:2.0; value:1.5; stepSize:0.05
                        Layout.fillWidth:true; Material.accent:Material.Cyan
                        onValueChanged: maxLinear = value
                    }
                    Label { text: "角速度 " + maxAngular.toFixed(2) + " rad/s"; font.pixelSize: 9; font.family:"monospace"; color:"#80cbc4" }
                    Slider {
                        id: angularSlider; from:0.1; to:3.14; value:2.14; stepSize:0.05
                        Layout.fillWidth:true; Material.accent:Material.Cyan
                        onValueChanged: maxAngular = value
                    }
                }
            }
        }

        // ── Joystick area ──
        Item {
            Layout.fillWidth: true; Layout.fillHeight: true
            opacity: enabledMove ? 1.0 : 0.4
            Behavior on opacity { NumberAnimation { duration: 200 } }

            Rectangle {
                id: joyBase
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height) * 0.65
                height: width; radius: width / 2
                color: "#0d1424"
                border.color: enabledMove ? "#00e5ff33" : "#1e3a5f"; border.width: 3

                Rectangle { anchors.horizontalCenter: parent.horizontalCenter; width: 2; height: parent.height; color: "#1a3050" }
                Rectangle { anchors.verticalCenter: parent.verticalCenter; height: 2; width: parent.width; color: "#1a3050" }
                Rectangle {
                    anchors.centerIn: parent; width: parent.width*0.2; height:width; radius:width/2
                    color:"transparent"; border.color:"#1a3050"; border.width:1
                }
            }

            Rectangle {
                id: joyThumb
                width: joyBase.width*0.3; height:width; radius:width/2
                color: active ? "#00e5ff" : "#004d5a"
                border.color: "#00e5ff"; border.width:2
                x: joyBase.x + joyBase.width/2 - width/2 + (joyX * joyBase.width * 0.35)
                y: joyBase.y + joyBase.height/2 - height/2 + (joyY * joyBase.height * 0.35)
                Behavior on color { ColorAnimation { duration:150 } }
            }

            MouseArea {
                id: joyMouse; anchors.fill: parent
                enabled: enabledMove
                onPressed: function(m) { active = true; updateJoy(m) }
                onPositionChanged: function(m) { if (active) updateJoy(m) }
                onReleased: { active = false; joyX = 0; joyY = 0; robotAPI.stopMove() }
                onCanceled: { active = false; joyX = 0; joyY = 0; robotAPI.stopMove() }
            }
        }

        // ── Info panel ──
        Rectangle {
            Layout.fillWidth: true; Layout.minimumHeight: 60
            color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1
            RowLayout {
                anchors.fill: parent; anchors.margins: 8; spacing: 8
                InfoCard { label:"电池"; value:robotAPI.batteryPercentage.toFixed(0)+"%"; icon:"🔋" }
                InfoCard { label:"实时线速"; value:robotAPI.linearVelX.toFixed(2)+" m/s"; icon:"▸" }
                InfoCard { label:"实时角速"; value:robotAPI.angularVelZ.toFixed(2)+" rad/s"; icon:"↻" }
                InfoCard { label:"指令线速"; value:(enabledMove?Math.abs(joyY)*maxLinear:0).toFixed(2); icon:"🎮" }
                InfoCard { label:"状态"; value:enabledMove?(active?"操控":"就绪"):"禁用"; icon:enabledMove?(active?"🟢":"🟡"):"🔴" }
            }
        }
    }

    function updateJoy(mouse) {
        if (!enabledMove) return
        var cx = joyBase.x + joyBase.width/2, cy = joyBase.y + joyBase.height/2
        var dx = mouse.x - cx, dy = mouse.y - cy
        var maxR = joyBase.width * 0.35
        var dist = Math.sqrt(dx*dx + dy*dy)
        if (dist > maxR) { dx = dx/dist*maxR; dy = dy/dist*maxR }
        joyX = dx / maxR
        joyY = -dy / maxR
        var ls = Math.abs(joyY) * maxLinear * (joyY<0?-1:1)
        var as = joyX * maxAngular
        var sa = joyX * 1.0
        robotAPI.startMove(ls, sa, as)
    }
}