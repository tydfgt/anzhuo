import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

ColumnLayout {
    id: root
    spacing: 0

    readonly property bool hasGpsFix: robotAPI.gpsStatus >= 0 && (Math.abs(robotAPI.gpsLatitude) > 0.0001 || Math.abs(robotAPI.gpsLongitude) > 0.0001)

    // ═══════════════════════════════════════════
    //  TOP STATUS BAR
    // ═══════════════════════════════════════════
    Rectangle {
        Layout.fillWidth: true
        height: 44
        color: "#0b101f"
        border.color: "#1a2a4a"; border.width: 1

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12
            spacing: 8

            Rectangle {
                width: 8; height: 8; radius: 4
                color: hasGpsFix ? "#00ff88" : "#ff3366"
                SequentialAnimation on opacity {
                    running: hasGpsFix; loops: Animation.Infinite
                    NumberAnimation { to: 0.3; duration: 800 }
                    NumberAnimation { to: 1.0; duration: 800 }
                }
            }

            Label { text: hasGpsFix ? "GPS已定位" : "GPS无信号"; font.pixelSize: 11; font.bold: true; color: hasGpsFix ? "#00ff88" : "#ff6b6b" }

            Rectangle { width: 1; height: 16; color: "#1e3a5f" }

            Label { text: "LAT "+robotAPI.gpsLatitude.toFixed(6); font.pixelSize: 9; font.family: "monospace"; color: "#80cbc4" }
            Label { text: "LON "+robotAPI.gpsLongitude.toFixed(6); font.pixelSize: 9; font.family: "monospace"; color: "#80cbc4" }

            Item { Layout.fillWidth: true }

            Rectangle { width: 7; height: 7; radius: 3; color: robotAPI.connected ? "#00ff88" : "#ff3366" }
            Label { text: robotAPI.connected ? "已连接" : "未连接"; font.pixelSize: 10; color: robotAPI.connected ? "#80cbc4" : "#ff6b6b" }

            Label { text: robotAPI.useMap ? ("│ "+robotAPI.useMap) : ""; font.pixelSize: 9; font.family: "monospace"; color: "#546e7a" }
        }
    }

    // ═══════════════════════════════════════════
    //  MAP IMAGE AREA
    // ═══════════════════════════════════════════
    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 240
        color: "#0d1117"
        border.color: robotAPI.mapping ? "#004d40" : "#1a1a2e"
        border.width: 1

        Image {
            id: mapImage
            anchors.fill: parent
            anchors.margins: 4
            fillMode: Image.PreserveAspectFit
            cache: false
            source: robotAPI.mapImageUrl
            smooth: true

            // Scanning line overlay
            Canvas {
                anchors.fill: parent
                visible: robotAPI.mapping
                onPaint: {
                    var ctx = getContext('2d')
                    ctx.clearRect(0,0,width,height)
                    var y = (Date.now()/16) % height
                    var g = ctx.createLinearGradient(0,y-36,0,y+3)
                    g.addColorStop(0,"rgba(0,229,255,0)")
                    g.addColorStop(0.85,"rgba(0,229,255,0.18)")
                    g.addColorStop(1,"rgba(0,229,255,0)")
                    ctx.fillStyle = g; ctx.fillRect(0,y-36,width,40)
                }
                Timer { running: robotAPI.mapping; interval: 33; repeat: true; onTriggered: parent.requestPaint() }
            }

            // Placeholder
            Label {
                anchors.centerIn: parent
                visible: mapImage.status !== Image.Ready
                text: robotAPI.mapping ? "⌛ 等待建图数据…" : "⊙ 未选择地图 — 输入名称开始建图"
                font.pixelSize: 14; color: "#2a4560"; font.letterSpacing: 1
            }

            // Top-left badge
            Rectangle {
                anchors.top: parent.top; anchors.left: parent.left; anchors.margins: 6
                width: badgeText.width+14; height: badgeText.height+8; radius: 5
                color: "#dd080e1a"
                visible: robotAPI.mapping || robotAPI.mapName.length > 0
                Label {
                    id: badgeText; anchors.centerIn: parent
                    text: robotAPI.mapping ? ("⚡ 扫描中: "+robotAPI.mappingMapName) : ("📌 "+robotAPI.mapName)
                    font.pixelSize: 10; color: robotAPI.mapping ? "#00ff88" : "#80cbc4"; font.family: "monospace"
                }
            }

            // Top-right status
            Rectangle {
                anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 6
                width: statusRow.width+14; height: statusRow.height+8; radius: 5
                color: robotAPI.mapping ? "#dd002211" : "#dd0a0e1a"
                RowLayout {
                    id: statusRow; anchors.centerIn: parent; spacing: 5
                    Rectangle {
                        width: 7; height: 7; radius: 3
                        color: robotAPI.mapping ? "#00ff88" : "#455a64"
                        SequentialAnimation on opacity {
                            running: robotAPI.mapping; loops: Animation.Infinite
                            NumberAnimation { to: 0.15; duration: 600 }
                            NumberAnimation { to: 1.0; duration: 600 }
                        }
                    }
                    Label { text: robotAPI.mapping ? "建图中" : "就绪"; font.pixelSize: 10; color: robotAPI.mapping ? "#00ff88" : "#607d8b" }
                }
            }
        }
    }

    // ═══════════════════════════════════════════
    //  BOTTOM CONTROL PANEL
    // ═══════════════════════════════════════════
    Rectangle {
        Layout.fillWidth: true
        Layout.minimumHeight: panelCol.implicitHeight + 16
        color: "#0b101f"
        border.color: "#1a2a4a"; border.width: 1

        Flickable {
            anchors.fill: parent
            contentHeight: panelCol.implicitHeight + 12
            flickableDirection: Flickable.VerticalFlick
            clip: true; boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: panelCol
                anchors.left: parent.left; anchors.right: parent.right
                anchors.leftMargin: 10; anchors.rightMargin: 10
                anchors.topMargin: 6; spacing: 6

                // Error toast
                Rectangle {
                    Layout.fillWidth: true
                    height: errTxt.visible ? errTxt.implicitHeight + 10 : 0
                    color: "#22ff3366"; radius: 4
                    visible: robotAPI.lastError.length > 0
                    Label { id: errTxt; anchors.centerIn: parent; text: robotAPI.lastError; font.pixelSize: 10; color: "#ff6680"; font.family: "monospace"; wrapMode: Text.WordWrap }
                }

                // ── 建图控制 ──
                SectionTitle { sectionText: "⚙ 建图控制"; color: "#00e5ff" }

                RowLayout {
                    Layout.fillWidth: true; spacing: 6
                    TextField {
                        id: mapNameInput
                        Layout.fillWidth: true
                        placeholderText: "输入地图名称…"
                        placeholderTextColor: "#2a4560"
                        color: "#e0e0e0"; font.pixelSize: 13; font.family: "monospace"
                        enabled: !robotAPI.mapping
                        background: Rectangle { radius: 5; color: "#0d1424"; border.color: mapNameInput.activeFocus ? "#00e5ff" : "#1a3050"; border.width: 1 }
                    }
                    CyberButton { text: "▶ 开始扫描"; highlighted: true; Layout.preferredWidth: 120; enabled: !robotAPI.mapping && mapNameInput.text.length > 0 && robotAPI.connected; onClicked: robotAPI.beginMap(mapNameInput.text) }
                }

                RowLayout {
                    Layout.fillWidth: true; spacing: 6
                    CyberButton { text: "✓ 保存并停止"; Layout.fillWidth: true; enabled: robotAPI.mapping; Material.accent: Material.Green; onClicked: robotAPI.stopScanMap() }
                    CyberButton { text: "✗ 取消不保存"; Layout.fillWidth: true; enabled: robotAPI.mapping; Material.accent: Material.Red; onClicked: robotAPI.cancelScanMap() }
                    CyberButton { text: "↻ 截取画面"; Layout.fillWidth: true; enabled: !robotAPI.mapping && robotAPI.connected; onClicked: robotAPI.refreshMapImage() }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#12203a" }

                // ── 地图管理 ──
                SectionTitle { sectionText: "🗂 地图管理"; color: "#80cbc4" }

                RowLayout {
                    Layout.fillWidth: true; spacing: 6
                    CyberButton { text: "↻ 刷新列表"; onClicked: robotAPI.fetchMapList() }
                    CyberButton { text: "◎ 当前地图"; onClicked: robotAPI.fetchUseMap() }
                    Item { Layout.fillWidth: true }
                    Label { text: robotAPI.useMap ? "使用中: "+robotAPI.useMap : ""; font.pixelSize: 9; color: "#00e5ff"; font.family: "monospace"; elide: Text.ElideRight; Layout.maximumWidth: 150 }
                }

                ListView {
                    id: mapListView
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(contentHeight+6, 200)
                    clip: true; spacing: 4
                    model: robotAPI.mapList
                    interactive: contentHeight > 200

                    delegate: Rectangle {
                        width: mapListView.width; height: 44; radius: 6
                        color: "#0d1424"
                        border.color: mName===robotAPI.useMap ? "#00e5ff44" : "#121f35"
                        border.width: mName===robotAPI.useMap ? 2 : 1

                        property string mName: { if(modelData instanceof Object) return modelData.map_name||modelData.name||modelData.toString(); return String(modelData) }
                        property bool isActive: mName===robotAPI.useMap

                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 4; spacing: 6
                            Rectangle { width: 5; height: 5; radius: 2; color: isActive ? "#00e5ff" : "transparent" }
                            Label { text: mName; font.pixelSize: 12; font.family: "monospace"; color: isActive ? "#00e5ff" : "#b0bec5"; Layout.fillWidth: true; elide: Text.ElideRight }
                            Rectangle { visible: isActive; width: 30; height: 16; radius: 8; color: "#002a33"; Label { anchors.centerIn: parent; text:"使用"; font.pixelSize:8; color:"#00e5ff" } }
                            CyberButton { text:"查看"; Layout.preferredHeight:28; onClicked: robotAPI.fetchMapPng(mName) }
                            CyberButton { text:"详情"; Layout.preferredHeight:28; onClicked: robotAPI.fetchSingleMapInfo(mName) }
                            CyberButton { text:"删除"; Layout.preferredHeight:28; Material.accent: Material.Red; onClicked: robotAPI.deleteMap(mName) }
                        }
                    }
                }

                Label { Layout.fillWidth: true; visible: robotAPI.mapList.length===0 && robotAPI.connected; text:"暂无已保存的地图"; font.pixelSize: 11; color: "#2a4560"; horizontalAlignment: Text.AlignHCenter }
            }
        }
    }
}
