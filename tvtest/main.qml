import QtQuick
import QtQuick.Controls

Window {
    id: root
    visible: true
    width: 1920
    height: 1080
    title: "巡检机器人监测平台"
    color: "#FFFFFF"

    Component.onCompleted: keyHandler.forceActiveFocus()

    // ── 按键处理（必须用 Item，Window 不支持 Keys）──
    Item {
        id: keyHandler
        anchors.fill: parent

        Keys.onBackPressed: (event) => {
            event.accepted = true
            exitOverlay.visible = !exitOverlay.visible
        }
    }

    // ── 主界面 ──
    Column {
        anchors.centerIn: parent
        spacing: 60

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width * 0.85
            text: "欢迎使用巡检机器人广州基地监测平台"
            font.pixelSize: 52
            font.weight: Font.Bold
            color: "#1a1a1a"
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: "qrc:/hengbanlogo.png"
            width: 1000
            fillMode: Image.PreserveAspectFit
            smooth: true
        }
    }

    // ── 退出确认弹窗（纯 Rectangle，不用 Dialog/Button）──
    Rectangle {
        id: exitOverlay
        anchors.fill: parent
        color: "#80000000"
        visible: false
        z: 100

        // 拦截所有点击（防止点到后面）
        MouseArea { anchors.fill: parent }

        // 弹窗卡片
        Rectangle {
            id: dialogCard
            anchors.centerIn: parent
            width: 560
            height: 320
            color: "#FFFFFF"
            border.color: "#cccccc"
            border.width: 2
            radius: 12
            focus: true

            property int selectedIndex: 0

            Keys.onPressed: (event) => {
                if (event.key === Qt.Key_Left) {
                    selectedIndex = 0
                    event.accepted = true
                } else if (event.key === Qt.Key_Right) {
                    selectedIndex = 1
                    event.accepted = true
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                           || event.key === Qt.Key_Space || event.key === Qt.Key_Select) {
                    if (selectedIndex === 0) {
                        exitOverlay.visible = false
                    } else {
                        fastQuit.quit()
                    }
                    event.accepted = true
                }
            }

            Column {
                anchors.centerIn: parent
                spacing: 30

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "确定要退出应用吗？"
                    font.pixelSize: 32
                    color: "#333333"
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 50

                    // 取消
                    Rectangle {
                        width: 160; height: 60
                        color: dialogCard.selectedIndex === 0 ? "#e3f2fd" : "#f5f5f5"
                        border.color: dialogCard.selectedIndex === 0 ? "#1976d2" : "#cccccc"
                        border.width: dialogCard.selectedIndex === 0 ? 4 : 1
                        radius: 8
                        Text {
                            anchors.centerIn: parent
                            text: "取  消"
                            font.pixelSize: 28
                            color: "#333333"
                        }
                    }
                    // 确定
                    Rectangle {
                        width: 160; height: 60
                        color: dialogCard.selectedIndex === 1 ? "#b71c1c" : "#ef9a9a"
                        border.color: dialogCard.selectedIndex === 1 ? "#ffeb3b" : "#c62828"
                        border.width: dialogCard.selectedIndex === 1 ? 4 : 1
                        radius: 8
                        Text {
                            anchors.centerIn: parent
                            text: "确  定"
                            font.pixelSize: 28
                            color: "#FFFFFF"
                        }
                    }
                }
            }
        }

        // 弹窗打开/关闭时管理焦点
        onVisibleChanged: {
            if (visible) {
                dialogCard.selectedIndex = 0
                dialogCard.forceActiveFocus()
            } else {
                keyHandler.forceActiveFocus()
            }
        }
    }
}
