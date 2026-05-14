import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15
import AGVNav 1.0

Item {
    id: root

    property string mode: ""           // "" | "edit" | "execute"
    property string selectedMapName: ""
    property var taskItems: []         // [{name, mapName, type, moveType, cameraPan, ...}, ...]
    property int currentExecIndex: -1
    property bool executing: false
    property bool paused: false
    property int currentLoop: 0
    property int totalLoops: 1

    // ── Persistence ──

    Component.onCompleted: _loadTaskChain()

    onModeChanged: {
        if (mode === "edit") {
            mjpegStreamer.start()
            piAPI.fetchGpioStatus()
            piAPI.fetchCameraPosition()
        } else if (mode === "execute") {
            // video starts when execution begins
        } else {
            // leaving edit/execute — stop streamer and save
            mjpegStreamer.stop()
            _saveTaskChain()
        }
    }

    function _saveTaskChain() {
        var data = { mapName: selectedMapName, items: taskItems }
        robotAPI.saveTaskChain(JSON.stringify(data))
    }

    function _loadTaskChain() {
        var json = robotAPI.loadTaskChain()
        if (json.length === 0) return
        try {
            var data = JSON.parse(json)
            if (data.mapName) selectedMapName = data.mapName
            if (data.items && data.items.length > 0) taskItems = data.items
        } catch(e) {}
    }

    // ── Mode Selection ──
    Item {
        visible: mode === ""
        anchors.fill: parent

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 12

            // Title
            Label {
                text: "任务链"
                font.pixelSize: 28
                font.bold: true
                color: "#00e5ff"
                Layout.alignment: Qt.AlignHCenter
            }

            Label {
                text: selectedMapName ? ("地图: " + selectedMapName + " | " + taskItems.length + " 个点") : "选择操作模式"
                font.pixelSize: 13
                color: selectedMapName ? "#80cbc4" : "#546e7a"
                Layout.alignment: Qt.AlignHCenter
            }

            CyberButton {
                text: "编辑任务链"
                Layout.fillWidth: true
                Layout.preferredHeight: 56
                onClicked: {
                    robotAPI.fetchMapList()
                    mode = "edit"
                }
            }

            CyberButton {
                text: "执行任务链"
                Layout.fillWidth: true
                Layout.preferredHeight: 56
                highlighted: true
                enabled: taskItems.length > 0
                onClicked: {
                    robotAPI.fetchMapList()
                    mode = "execute"
                }
            }

            CyberButton {
                text: "清除保存的任务链"
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                visible: taskItems.length > 0
                onClicked: {
                    taskItems = []
                    selectedMapName = ""
                    robotAPI.saveTaskChain("")
                }
            }

            // ── Position list section ──
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#0b101f"
                border.color: "#1a2a4a"; border.width: 1
                radius: 4

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4

                    // Map selector + refresh
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Label { text: "地图:"; font.pixelSize: 11; color: "#546e7a" }

                        ComboBox {
                            id: posMapCombo
                            Layout.fillWidth: true
                            model: {
                                var names = []
                                for (var i = 0; i < robotAPI.mapList.length; i++) {
                                    var d = robotAPI.mapList[i]
                                    if (d instanceof Object) names.push(d.map_name || d.name || d.toString())
                                    else names.push(String(d))
                                }
                                return names
                            }
                            displayText: currentText || "选择地图"
                            Material.accent: Material.Cyan
                            onActivated: {
                                robotAPI.fetchPositionList(currentText)
                            }
                        }

                        DPadButton {
                            text: "刷新"
                            enabled: posMapCombo.currentText.length > 0
                            onClicked: robotAPI.fetchPositionList(posMapCombo.currentText)
                        }
                    }

                    Label {
                        text: robotAPI.positionList.length + " 个导航点"
                        font.pixelSize: 10; color: "#546e7a"
                    }

                    // Position list
                    ListView {
                        id: posListView
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: robotAPI.positionList.length
                        spacing: 2

                        delegate: Rectangle {
                            width: posListView.width
                            height: 36
                            color: "#0d1424"
                            radius: 3

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8; anchors.rightMargin: 4
                                spacing: 6

                                Label {
                                    text: {
                                        var p = robotAPI.positionList[index]
                                        var pName = p.position_name || p.name || ""
                                        var pType = p.type !== undefined ? p.type : 2
                                        return (index + 1) + ". " + pName + " [" + _typeNames[pType] + "]"
                                    }
                                    font.pixelSize: 10; color: "#00e5ff"
                                    font.family: "monospace"
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }

                                DPadButton {
                                    text: "删除"; width: 40; height: 28
                                    onClicked: {
                                        var p = robotAPI.positionList[index]
                                        var pName = p.position_name || p.name || ""
                                        var mapName = posMapCombo.currentText
                                        if (pName.length > 0 && mapName.length > 0) {
                                            robotAPI.deletePosition(mapName, pName)
                                        }
                                    }
                                }
                            }
                        }

                        Label {
                            anchors.centerIn: parent
                            text: posMapCombo.currentText.length === 0 ? "请选择地图" : "无导航点"
                            color: "#546e7a"; font.pixelSize: 11
                            visible: robotAPI.positionList.length === 0
                        }
                    }
                }
            }
        }
    }

    // ── Edit Mode ──
    Item {
        visible: mode === "edit"
        anchors.fill: parent

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Top bar: map selector + end button
            Rectangle {
                Layout.fillWidth: true; height: 48
                color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12
                    spacing: 8

                    Label { text: "地图:"; font.pixelSize: 12; color: "#546e7a" }

                    ComboBox {
                        id: editMapCombo
                        Layout.fillWidth: true
                        model: {
                            var names = []
                            for (var i = 0; i < robotAPI.mapList.length; i++) {
                                var d = robotAPI.mapList[i]
                                if (d instanceof Object) names.push(d.map_name || d.name || d.toString())
                                else names.push(String(d))
                            }
                            return names
                        }
                        displayText: currentText || "选择地图"
                        Material.accent: Material.Cyan
                        onActivated: {
                            selectedMapName = currentText
                            robotAPI.fetchPositionList(currentText)
                            piAPI.fetchGpioStatus()
                            piAPI.fetchCameraPosition()
                        }
                    }

                    CyberButton {
                        text: "结束编辑"
                        onClicked: mode = ""
                    }
                }
            }

            // Video area
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 160
                Layout.preferredHeight: parent.height * 0.45
                color: "#070b14"
                border.color: "#1a3a5c"; border.width: 1; radius: 4
                clip: true

                MjpegVideoItem {
                    id: editVideo
                    anchors.fill: parent
                    anchors.margins: 2
                    streamer: mjpegStreamer
                }

                Label {
                    anchors.centerIn: parent
                    text: mjpegStreamer.streaming ? "" : "无视频信号"
                    color: "#546e7a"; font.pixelSize: 12
                    z: -1
                }
            }

            // Camera PTZ + Push rod controls
            Rectangle {
                Layout.fillWidth: true; height: 72
                color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 4; spacing: 2

                    // PTZ row
                    RowLayout {
                        Layout.fillWidth: true; spacing: 4

                        Label { text: "云台:"; font.pixelSize: 9; color: "#546e7a" }

                        DPadButton { text: "↑"; onClicked: piAPI.cameraPtz("up") }
                        DPadButton { text: "↓"; onClicked: piAPI.cameraPtz("down") }
                        DPadButton { text: "←"; onClicked: piAPI.cameraPtz("left") }
                        DPadButton { text: "→"; onClicked: piAPI.cameraPtz("right") }

                        Label { text: "变倍:"; font.pixelSize: 9; color: "#546e7a"; Layout.leftMargin: 4 }
                        DPadButton { text: "+"; onClicked: piAPI.cameraPtz("zi") }
                        DPadButton { text: "-"; onClicked: piAPI.cameraPtz("zo") }

                        Label { text: "灯:"; font.pixelSize: 9; color: "#546e7a"; Layout.leftMargin: 4 }
                        DPadButton { text: "开"; onClicked: piAPI.cameraPtz("light_on") }
                        DPadButton { text: "关"; onClicked: piAPI.cameraPtz("light_off") }

                        Item { Layout.fillWidth: true }

                        Label {
                            text: "P:" + piAPI.cameraPan + " T:" + piAPI.cameraTilt + " Z:" + piAPI.cameraZoom
                            font.pixelSize: 8; font.family: "monospace"; color: "#80cbc4"
                        }
                    }

                    // Push rod row
                    RowLayout {
                        Layout.fillWidth: true; spacing: 4

                        Label { text: "推杆:"; font.pixelSize: 9; color: "#546e7a" }
                        DPadButton {
                            text: "上升22"
                            highlighted: piAPI.gpio22
                            onClicked: piAPI.gpioOn(22)
                        }
                        DPadButton {
                            text: "下降27"
                            highlighted: piAPI.gpio27
                            onClicked: piAPI.gpioOn(27)
                        }
                        DPadButton {
                            text: "停升"
                            onClicked: piAPI.gpioOff(22)
                        }
                        DPadButton {
                            text: "停降"
                            onClicked: piAPI.gpioOff(27)
                        }

                        Item { Layout.fillWidth: true }

                        Label {
                            text: "升:" + (piAPI.gpio22 ? "ON" : "OFF") + " 降:" + (piAPI.gpio27 ? "ON" : "OFF")
                            font.pixelSize: 8; font.family: "monospace"; color: "#80cbc4"
                        }
                    }
                }
            }

            // Record button + task list
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 100
                color: "#0b101f"
                border.color: "#1a2a4a"; border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6; spacing: 4

                    CyberButton {
                        text: "● 记录当前点"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        highlighted: true
                        enabled: selectedMapName.length > 0
                        onClicked: recordNameDialog.open()
                    }

                    // Task items list
                    ListView {
                        id: editTaskList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: taskItems.length
                        spacing: 2

                        delegate: Rectangle {
                            width: editTaskList.width
                            height: 32
                            color: "#0d1424"
                            radius: 3

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8; anchors.rightMargin: 4
                                spacing: 6

                                Label {
                                    text: (index + 1) + ". " + taskItems[index].name +
                                          " [" + _typeNames[taskItems[index].type] + "]" +
                                          " " + _moveTypeNames[taskItems[index].moveType]
                                    font.pixelSize: 10; color: "#00e5ff"
                                    font.family: "monospace"
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                DPadButton {
                                    text: "↑"; width: 28; height: 28
                                    enabled: index > 0
                                    onClicked: {
                                        var items = taskItems
                                        items.splice(index - 1, 0, items.splice(index, 1)[0])
                                        taskItems = items
                                    }
                                }
                                DPadButton {
                                    text: "↓"; width: 28; height: 28
                                    enabled: index < taskItems.length - 1
                                    onClicked: {
                                        var items = taskItems
                                        items.splice(index + 1, 0, items.splice(index, 1)[0])
                                        taskItems = items
                                    }
                                }
                                DPadButton {
                                    text: "×"; width: 28; height: 28
                                    onClicked: {
                                        var items = taskItems
                                        items.splice(index, 1)
                                        taskItems = items
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Record name dialog — with type and moveType selectors
        Dialog {
            id: recordNameDialog
            title: "记录导航点"
            modal: true
            Material.accent: Material.Cyan

            ColumnLayout {
                spacing: 8

                Label { text: "地图: " + selectedMapName; color: "#b0bec5"; font.pixelSize: 11 }

                TextField {
                    id: posNameField
                    placeholderText: "导航点名称"
                    Layout.fillWidth: true
                    Material.accent: Material.Cyan
                }

                // Point type selector
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label { text: "类型:"; font.pixelSize: 11; color: "#546e7a" }

                    ComboBox {
                        id: posTypeCombo
                        Layout.fillWidth: true
                        model: ["导航点", "初始化点", "充电点", "RFID点", "注水点", "排水点", "二维码点", "导航结束点"]
                        currentIndex: 0
                        Material.accent: Material.Cyan
                    }
                }

                // Move type selector
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label { text: "导航:"; font.pixelSize: 11; color: "#546e7a" }

                    ComboBox {
                        id: moveTypeCombo
                        Layout.fillWidth: true
                        model: ["前进导航", "后退导航", "横移导航"]
                        currentIndex: 0
                        Material.accent: Material.Cyan
                    }
                }

                RowLayout {
                    spacing: 8

                    CyberButton {
                        text: "取消"
                        onClicked: recordNameDialog.close()
                    }
                    CyberButton {
                        text: "记录"
                        highlighted: true
                        enabled: posNameField.text.length > 0
                        onClicked: {
                            var name = posNameField.text
                            // Map combo index to API values
                            var typeMap = [2, 0, 1, 3, 4, 5, 11, 12]
                            var moveMap = [1, 2, 3]
                            var pType = typeMap[posTypeCombo.currentIndex]
                            var mType = moveMap[moveTypeCombo.currentIndex]

                            robotAPI.savePosition(name, selectedMapName, pType, mType, true)

                            // Save current camera position as a preset
                            var presetIdx = taskItems.length + 1  // 1-based, unique per task item
                            piAPI.cameraPresetSet(presetIdx)

                            var item = {
                                name: name,
                                mapName: selectedMapName,
                                type: pType,
                                moveType: mType,
                                cameraPresetIdx: presetIdx,
                                cameraPan: piAPI.cameraPan,
                                cameraTilt: piAPI.cameraTilt,
                                cameraZoom: piAPI.cameraZoom,
                                lightOn: piAPI.lightOn,
                                wiperOn: piAPI.wiperOn,
                                gpio22On: piAPI.gpio22,
                                gpio27On: piAPI.gpio27
                            }
                            var items = taskItems
                            items.push(item)
                            taskItems = items
                            posNameField.text = ""
                            posTypeCombo.currentIndex = 0
                            moveTypeCombo.currentIndex = 0
                            recordNameDialog.close()
                        }
                    }
                }
            }
        }
    }

    // ── Execute Mode ──
    Item {
        visible: mode === "execute"
        anchors.fill: parent

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Top bar
            Rectangle {
                Layout.fillWidth: true; height: 48
                color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12
                    spacing: 8

                    Label {
                        text: "任务执行"
                        font.pixelSize: 16; font.bold: true; color: "#00e5ff"
                    }

                    Item { Layout.fillWidth: true }

                    Label {
                        text: "地图: " + selectedMapName
                        font.pixelSize: 11; color: "#80cbc4"
                    }

                    Label {
                        text: executing ? ("进度: " + (currentExecIndex + 1) + "/" + taskItems.length + (totalLoops > 1 ? " | 轮次 " + (currentLoop + 1) + "/" + totalLoops : "")) : "就绪"
                        font.pixelSize: 11; color: "#76ff03"
                    }

                    CyberButton {
                        text: "返回"
                        onClicked: {
                            executing = false
                            paused = false
                            mode = ""
                        }
                    }
                }
            }

            // Loop control
            Rectangle {
                Layout.fillWidth: true; height: 40
                color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1
                visible: !executing

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12
                    spacing: 8

                    Label { text: "地图:"; font.pixelSize: 10; color: "#546e7a" }

                    ComboBox {
                        id: execMapCombo
                        Layout.fillWidth: true
                        model: {
                            var names = []
                            for (var i = 0; i < robotAPI.mapList.length; i++) {
                                var d = robotAPI.mapList[i]
                                if (d instanceof Object) names.push(d.map_name || d.name || d.toString())
                                else names.push(String(d))
                            }
                            return names
                        }
                        displayText: currentText || "选择地图"
                        Material.accent: Material.Cyan
                        onActivated: {
                            selectedMapName = currentText
                            robotAPI.fetchPositionList(currentText)
                        }
                    }

                    CheckBox {
                        id: loopCheck
                        text: "循环"
                        Material.accent: Material.Cyan
                    }

                    SpinBox {
                        id: loopCountSpin
                        from: 1; to: 99; value: 2
                        enabled: loopCheck.checked
                        Material.accent: Material.Cyan
                    }
                }
            }

            // Video
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 100
                Layout.preferredHeight: parent.height * 0.25
                color: "#070b14"
                border.color: "#1a3a5c"; border.width: 1; radius: 4
                clip: true

                MjpegVideoItem {
                    anchors.fill: parent
                    anchors.margins: 2
                    streamer: mjpegStreamer
                }

                Label {
                    anchors.centerIn: parent
                    text: mjpegStreamer.streaming ? "" : "无视频信号"
                    color: "#546e7a"; font.pixelSize: 12
                    z: -1
                }
            }

            // Status
            Rectangle {
                Layout.fillWidth: true; height: 36
                color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1

                Label {
                    anchors.centerIn: parent
                    text: {
                        if (!executing) return "等待开始"
                        if (paused) return "已暂停"
                        if (currentExecIndex >= 0 && currentExecIndex < taskItems.length)
                            return "导航中 → " + taskItems[currentExecIndex].name
                        return "已完成"
                    }
                    font.pixelSize: 13; font.bold: true
                    color: executing ? (paused ? "#ffab00" : "#76ff03") : "#546e7a"
                }
            }

            // Task list with status
            ListView {
                id: execTaskList
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 80
                clip: true
                model: taskItems.length
                spacing: 2

                delegate: Rectangle {
                    width: execTaskList.width
                    height: 36
                    color: "#0d1424"
                    radius: 3
                    border.color: index === currentExecIndex ? "#00e5ff" : "transparent"
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8; anchors.rightMargin: 8
                        spacing: 6

                        Label {
                            text: {
                                if (index < currentExecIndex) return "OK"
                                if (index === currentExecIndex) return executing ? ">" : "OK"
                                return "-"
                            }
                            font.pixelSize: 12
                        }
                        Label {
                            text: (index + 1) + ". " + taskItems[index].name
                            font.pixelSize: 11
                            color: index <= currentExecIndex ? "#00e5ff" : "#546e7a"
                            font.family: "monospace"
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: index < currentExecIndex ? "已上传" : (index === currentExecIndex && executing ? "执行中" : "")
                            font.pixelSize: 9; color: "#80cbc4"
                        }
                    }
                }
            }

            // Control buttons
            Rectangle {
                Layout.fillWidth: true; height: 52
                color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 6; spacing: 6

                    CyberButton {
                        text: "开始执行"
                        highlighted: true
                        enabled: !executing && taskItems.length > 0 && selectedMapName.length > 0
                        Layout.fillWidth: true
                        onClicked: startExecution()
                    }
                    CyberButton {
                        text: paused ? "恢复" : "暂停"
                        enabled: executing
                        Layout.fillWidth: true
                        onClicked: {
                            if (paused) {
                                robotAPI.resumeTaskQueue()
                                paused = false
                            } else {
                                robotAPI.pauseTaskQueue()
                                paused = true
                            }
                        }
                    }
                    CyberButton {
                        text: "停止"
                        enabled: executing
                        Layout.fillWidth: true
                        onClicked: {
                            executing = false
                            paused = false
                            currentExecIndex = -1
                        }
                    }
                }
            }
        }
    }

    // ── Type display helpers ──
    property var _typeNames: { 0: "初始化", 1: "充电", 2: "导航", 3: "RFID", 4: "注水", 5: "排水", 11: "二维码", 12: "结束" }
    property var _moveTypeNames: { 1: "前进", 2: "后退", 3: "横移" }

    // ── Persistence via C++ (robotAPI.saveTaskChain / loadTaskChain) ──
    // We add two Q_INVOKABLE methods to RobotAPI for this.

    // ── Functions ──

    function startExecution() {
        if (taskItems.length === 0 || selectedMapName.length === 0) return
        executing = true
        paused = false
        currentExecIndex = -1
        currentLoop = 0
        totalLoops = loopCheck.checked ? loopCountSpin.value : 1
        mjpegStreamer.start()
        executeNextPoint()
    }

    function executeNextPoint() {
        currentExecIndex++
        if (currentExecIndex >= taskItems.length) {
            // One round done
            currentLoop++
            if (currentLoop < totalLoops) {
                // Start next round
                currentExecIndex = 0
            } else {
                // All rounds done
                executing = false
                currentExecIndex = -1
                return
            }
        }

        var item = taskItems[currentExecIndex]

        // Build single-point task and send (no loop on robot side, we handle looping here)
        var tasks = [{ name: item.name, mapName: item.mapName }]
        robotAPI.startTaskQueue(false, 1, selectedMapName, "", tasks)

        // Start polling for completion
        execPollTimer.start()
    }

    // Timer to poll task completion
    Timer {
        id: execPollTimer
        interval: 1000
        repeat: true
        onTriggered: {
            if (!executing || paused) return
            robotAPI.checkTaskFinished()
        }
    }

    // React to task finished
    Connections {
        target: robotAPI
        function onTaskFinishedChanged() {
            if (!executing || !robotAPI.taskFinished) return
            execPollTimer.stop()

            var item = taskItems[currentExecIndex]
            if (item) {
                // Restore GPIO
                if (item.gpio22On) piAPI.gpioOn(22); else piAPI.gpioOff(22)
                if (item.gpio27On) piAPI.gpioOn(27); else piAPI.gpioOff(27)

                // Restore camera position via preset
                if (item.cameraPresetIdx > 0) {
                    piAPI.cameraPresetGoto(item.cameraPresetIdx)
                }

                // Restore light
                if (item.lightOn) piAPI.cameraPtz("light_on")
                else piAPI.cameraPtz("light_off")

                // Restore wiper
                if (item.wiperOn) piAPI.cameraPtz("wiper_on")

                // Wait 3s for camera to stabilize, then capture
                captureDelayTimer.start()
            }
        }
    }

    Timer {
        id: captureDelayTimer
        interval: 3000
        repeat: false
        onTriggered: {
            if (!executing) return
            piAPI.cameraCapture()
        }
    }

    Connections {
        target: piAPI
        function onCaptureResult(ok, file) {
            if (!executing) return
            executeNextPoint()
        }
    }
}
