import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15
import QtQuick.Layouts 1.15

Item {
    id: root

    property string currentMapName: robotAPI.useMap || ""
    property var pickedVertices: []
    property int mapGridW: 250
    property int mapGridH: 250

    ColumnLayout {
        anchors.fill: parent; spacing: 0

        Rectangle {
            Layout.fillWidth: true; height: 44
            color: "#0b101f"; border.color: "#1a2a4a"; border.width: 1
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8; spacing: 6
                Label { text:"地图: "+(currentMapName||"未选择"); font.pixelSize:11; color:"#00e5ff"; font.family:"monospace"; Layout.fillWidth:true; elide:Text.ElideRight }
                CyberButton { text:"切换"; Layout.preferredHeight:30; onClicked:switchDialog.open() }
                CyberButton { text:"加载区域"; Layout.preferredHeight:30; onClicked:{ if(currentMapName) robotAPI.getObstacle(currentMapName) } }
                CyberButton { text:"开始绘制"; highlighted:true; Layout.preferredHeight:30; onClicked:{ pickedVertices=[]; drawDialog.open() } }
            }
        }

        Rectangle {
            Layout.fillWidth:true; Layout.fillHeight:true; Layout.minimumHeight:260
            color:"#0d1117"; border.color:"#1a1a2e"; border.width:1
            Image {
                anchors.fill:parent; anchors.margins:4
                fillMode:Image.PreserveAspectFit; cache:false
                source:robotAPI.mapEditorImageUrl||robotAPI.mapImageUrl; smooth:true
            }
            Label {
                anchors.centerIn:parent
                visible:!(robotAPI.mapEditorImageUrl||robotAPI.mapImageUrl)
                text:"请先切换地图 → 开始绘制"; font.pixelSize:14; color:"#37474f"
            }
        }

        Rectangle {
            Layout.fillWidth:true; Layout.minimumHeight:110
            color:"#0b101f"; border.color:"#1a2a4a"; border.width:1
            ColumnLayout {
                anchors.fill:parent; anchors.margins:8; spacing:4
                SectionTitle { sectionText:"📋 已保存区域"; color:"#80cbc4" }
                ScrollView {
                    Layout.fillWidth:true; Layout.fillHeight:true
                    Text {
                        text: {
                            try{
                                var d=JSON.parse(robotAPI.obstacleData||"{}")
                                var items=[],data=d.data||d
                                for(var k in data){var v=data[k];var c=(v.polygons||[]).length+(v.circles||[]).length;if(c>0)items.push(k+": "+c+"项")}
                                return items.length>0?items.join("\n"):"未加载区域数据"
                            }catch(e){return"未加载区域数据"}
                        }
                        font.pixelSize:10; font.family:"monospace"; color:"#546e7a"; padding:6
                    }
                }
            }
        }

        // ── Send section (appears when 4 vertices are picked) ──
        Rectangle {
            Layout.fillWidth:true; height: sendSec.visible ? sendCol.implicitHeight+16 : 0
            color:"#0b101f"; border.color:"#00e5ff"; border.width:1
            visible: pickedVertices.length===4
            ColumnLayout {
                id:sendCol
                anchors.left:parent.left; anchors.right:parent.right
                anchors.leftMargin:10; anchors.rightMargin:10; anchors.topMargin:8; spacing:6

                SectionTitle { sectionText:"📤 发送四边形到机器人"; color:"#00ff88" }

                // Coordinates
                Rectangle { Layout.fillWidth:true; height:coordTxt.implicitHeight+10; radius:4; color:"#0d1424"
                    Label {
                        id:coordTxt; anchors.centerIn:parent; font.pixelSize:10; font.family:"monospace"; color:"#80cbc4"
                        text: {
                            var a=[]
                            for(var i=0;i<pickedVertices.length;i++) a.push("("+Math.round(pickedVertices[i].ix/editImg.implicitWidth*mapGridW)+","+Math.round(pickedVertices[i].iy/editImg.implicitHeight*mapGridH)+")")
                            "顶点栅格坐标: "+a.join(" → ")
                        }
                    }
                }

                Label { text:"选择区域类型:"; font.pixelSize:12; color:"#00e5ff" }

                RowLayout { Layout.fillWidth:true; spacing:4
                    CyberButton { text:"虚拟墙"; Layout.fillWidth:true; highlighted:true; onClicked:saveQuad("obstacles") }
                    CyberButton { text:"减速带"; Layout.fillWidth:true; onClicked:saveQuad("decelerations") }
                }
                RowLayout { Layout.fillWidth:true; spacing:4
                    CyberButton { text:"斜坡"; Layout.fillWidth:true; onClicked:saveQuad("slopes") }
                    CyberButton { text:"窄道"; Layout.fillWidth:true; onClicked:saveQuad("displays") }
                }
                CyberButton { text:"✕ 取消"; Layout.fillWidth:true; Material.accent:Material.Red; onClicked:{pickedVertices=[]} }
            }
        }
    }

    // ── Fullscreen drawing dialog ──
    Dialog {
        id:drawDialog; title:""; modal:true; anchors.centerIn:parent
        width:parent.width; height:parent.height
        padding:0; topPadding:0; bottomPadding:0
        background:Rectangle{color:"#000000"}

        Item {
            anchors.fill:parent

            ColumnLayout {
                anchors.fill:parent; spacing:0

                // Top bar
                Rectangle {
                    Layout.fillWidth:true; height:48; color:"#cc000000"
                    RowLayout {
                        anchors.fill:parent; anchors.leftMargin:12; anchors.rightMargin:12; spacing:8
                        Label { text:pickedVertices.length+"/4 顶点"; font.pixelSize:16; font.bold:true; color:pickedVertices.length===4?"#00ff88":"#00e5ff" }
                        Item{Layout.fillWidth:true}
                        CyberButton { text:pickedVertices.length<4?"✓ 确定":"完成"; highlighted:true; Layout.preferredHeight:34; onClicked:{
                            if(pickedVertices.length<4) capturePoint()
                            else drawDialog.close()
                        }}
                        CyberButton { text:"✕ 关闭"; Layout.preferredHeight:34; Material.accent:Material.Red; onClicked:{pickedVertices=[];drawDialog.close()} }
                    }
                }

                // Scrollable map area
                Item {
                    Layout.fillWidth:true; Layout.fillHeight:true

                ScrollView {
                    id:scrollView; anchors.fill:parent
                    clip:true
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                    ScrollBar.vertical.policy: ScrollBar.AlwaysOff
                    contentWidth: editImg.implicitWidth * zoomSlider.value
                    contentHeight: editImg.implicitHeight * zoomSlider.value

                    Image {
                        id:editImg
                        width: implicitWidth * zoomSlider.value
                        height: implicitHeight * zoomSlider.value
                        fillMode: Image.PreserveAspectFit; cache:false
                        source: robotAPI.mapEditorImageUrl || robotAPI.mapImageUrl
                        smooth: true

                        Canvas {
                            anchors.fill:parent
                            onPaint:{
                                var ctx=getContext('2d');ctx.clearRect(0,0,width,height)
                                if(pickedVertices.length===0)return
                                for(var i=0;i<pickedVertices.length;i++){
                                    ctx.beginPath();ctx.arc(pickedVertices[i].ix*zoomSlider.value,pickedVertices[i].iy*zoomSlider.value,10,0,2*Math.PI)
                                    ctx.fillStyle="#00e5ff";ctx.fill();ctx.strokeStyle="#fff";ctx.lineWidth=2;ctx.stroke()
                                    ctx.font="bold 14px monospace";ctx.fillStyle="#fff"
                                    ctx.fillText("P"+(i+1),pickedVertices[i].ix*zoomSlider.value-4,pickedVertices[i].iy*zoomSlider.value-14)
                                }
                                if(pickedVertices.length>=2){
                                    ctx.beginPath();ctx.strokeStyle="rgba(0,229,255,0.7)";ctx.lineWidth=3
                                    ctx.moveTo(pickedVertices[0].ix*zoomSlider.value,pickedVertices[0].iy*zoomSlider.value)
                                    for(var j=1;j<pickedVertices.length;j++)ctx.lineTo(pickedVertices[j].ix*zoomSlider.value,pickedVertices[j].iy*zoomSlider.value)
                                    if(pickedVertices.length>=3)ctx.lineTo(pickedVertices[0].ix*zoomSlider.value,pickedVertices[0].iy*zoomSlider.value)
                                    ctx.stroke()
                                }
                            }
                        }
                    }
                }

                // Crosshair (fixed center)
                Item {
                    anchors.centerIn:parent; width:56; height:56
                    Rectangle{anchors.centerIn:parent;width:56;height:2;color:"#00e5ff"}
                    Rectangle{anchors.centerIn:parent;width:2;height:56;color:"#00e5ff"}
                    Rectangle{anchors.centerIn:parent;width:10;height:10;radius:5;color:"#00e5ff";border.color:"#fff";border.width:1}
                }
            }

            // Bottom bar: slider + buttons
            Rectangle {
                Layout.fillWidth:true; height:60; color:"#cc000000"
                RowLayout {
                    anchors.fill:parent; anchors.leftMargin:10; anchors.rightMargin:10; spacing:8
                    CyberButton { text:"↩"; Layout.preferredHeight:30; onClicked:{if(pickedVertices.length>0){pickedVertices.pop();editImg.children[0].requestPaint()}} }
                    Label { text:"缩放:"; font.pixelSize:10; color:"#80cbc4" }
                    CyberButton { text:"−"; Layout.preferredHeight:30; Layout.preferredWidth:36; onClicked:zoomSlider.value=Math.max(0.3,zoomSlider.value-0.2) }
                    Slider {
                        id:zoomSlider
                        from:0.3; to:5.0; value:1.0; stepSize:0.05
                        Layout.fillWidth:true
                        Material.accent: Material.Cyan
                    }
                    CyberButton { text:"+"; Layout.preferredHeight:30; Layout.preferredWidth:36; onClicked:zoomSlider.value=Math.min(5.0,zoomSlider.value+0.2) }
                }
            }
        }
    }

    function capturePoint(){
        if(!scrollView||!editImg||editImg.implicitWidth<=0)return
        var sx = (scrollView.contentItem.contentX + scrollView.width/2) / zoomSlider.value
        var sy = (scrollView.contentItem.contentY + scrollView.height/2) / zoomSlider.value
        pickedVertices.push({ix:sx, iy:sy})
        editImg.children[0].requestPaint()
    }

    function saveQuad(type){
        var pts=[]
        for(var i=0;i<pickedVertices.length;i++){
            pts.push({x:Math.round(pickedVertices[i].ix/editImg.implicitWidth*mapGridW),y:Math.round(pickedVertices[i].iy/editImg.implicitHeight*mapGridH)})
        }
        var cmd=JSON.stringify([{type:"polygons",operation_type:"add",datas:pts}])
        var obs=JSON.parse(robotAPI.obstacleData||'{"data":{}}')
        var d=obs.data||obs
        if(!d[type])d[type]={circles:[],lines:[],polygons:[],polylines:[],rectangles:[]}
        d[type].polygons.push(pts);obs.data=d
        robotAPI.setObstacle(currentMapName,JSON.stringify(obs))
        robotAPI.editMap(currentMapName,cmd)
        pickedVertices=[];drawDialog.close()
    }

    // Switch dialog
    Dialog {
        id:switchDialog; title:"切换地图"; modal:true
        anchors.centerIn:parent; Material.accent:Material.Cyan
        ColumnLayout { spacing:8; width:300
            ListView {
                Layout.fillWidth:true; Layout.preferredHeight:200; clip:true
                model:robotAPI.mapList; spacing:4
                delegate:Rectangle {
                    width:parent.width; height:40; radius:4; color:"#0d1424"
                    border.color:mName===robotAPI.useMap?"#00e5ff44":"#121f35"; border.width:1
                    property string mName:{if(modelData instanceof Object)return modelData.map_name||modelData.name||String(modelData);return String(modelData)}
                    RowLayout {
                        anchors.fill:parent; anchors.leftMargin:10; anchors.rightMargin:6
                        Label{text:mName;font.pixelSize:13;font.family:"monospace";color:mName===robotAPI.useMap?"#00e5ff":"#b0bec5";Layout.fillWidth:true}
                        CyberButton{text:"选择";Layout.preferredHeight:28;onClicked:{currentMapName=mName;robotAPI.switchMap(mName);robotAPI.fetchMapPng(mName);robotAPI.getObstacle(mName);switchDialog.close()}}
                    }
                }
            }
            RowLayout{ CyberButton{text:"刷新";onClicked:robotAPI.fetchMapList()} Item{Layout.fillWidth:true} CyberButton{text:"关闭";onClicked:switchDialog.close()} }
        }
    }
}
}
