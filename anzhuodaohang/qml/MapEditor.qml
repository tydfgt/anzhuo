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
    }

    // ── Fullscreen drawing dialog ──
    Dialog {
        id:drawDialog; title:""; modal:true; anchors.centerIn:parent
        width:parent.width; height:parent.height
        padding:0; topPadding:0; bottomPadding:0
        background:Rectangle{color:"#000000"}

        Item {
            anchors.fill:parent

            PinchArea {
                id:pinchArea; anchors.fill:parent
                property real currentScale:1.0

                onPinchUpdated:function(pinch){
                    var ns=Math.max(0.3,Math.min(6.0,currentScale*pinch.scale))
                    mapImg.scale=ns
                }
                onPinchFinished:{currentScale=mapImg.scale;pinch.accepted=true}

                Flickable {
                    id:flick; anchors.fill:parent
                    contentWidth:mapImg.width*mapImg.scale
                    contentHeight:mapImg.height*mapImg.scale
                    boundsBehavior:Flickable.StopAtBounds; clip:true

                    Component.onCompleted:{
                        mapImg.scale=Math.min(pinchArea.width/mapImg.implicitWidth,pinchArea.height/mapImg.implicitHeight)
                        pinchArea.currentScale=mapImg.scale
                    }

                    Image {
                        id:mapImg
                        x:Math.max(0,(flick.width-width*scale)/2)
                        y:Math.max(0,(flick.height-height*scale)/2)
                        width:implicitWidth; height:implicitHeight
                        fillMode:Image.PreserveAspectFit; cache:false
                        source:robotAPI.mapEditorImageUrl||robotAPI.mapImageUrl; smooth:true
                        property real scale:1.0

                        Canvas {
                            anchors.fill:parent
                            onPaint:{
                                var ctx=getContext('2d');ctx.clearRect(0,0,width,height)
                                if(pickedVertices.length===0)return
                                for(var i=0;i<pickedVertices.length;i++){
                                    ctx.beginPath();ctx.arc(pickedVertices[i].ix,pickedVertices[i].iy,10,0,2*Math.PI)
                                    ctx.fillStyle="#00e5ff";ctx.fill();ctx.strokeStyle="#fff";ctx.lineWidth=2;ctx.stroke()
                                    ctx.font="bold 14px monospace";ctx.fillStyle="#fff"
                                    ctx.fillText("P"+(i+1),pickedVertices[i].ix-4,pickedVertices[i].iy-14)
                                }
                                if(pickedVertices.length>=2){
                                    ctx.beginPath();ctx.strokeStyle="rgba(0,229,255,0.7)";ctx.lineWidth=3
                                    ctx.moveTo(pickedVertices[0].ix,pickedVertices[0].iy)
                                    for(var j=1;j<pickedVertices.length;j++)ctx.lineTo(pickedVertices[j].ix,pickedVertices[j].iy)
                                    if(pickedVertices.length>=3)ctx.lineTo(pickedVertices[0].ix,pickedVertices[0].iy)
                                    ctx.stroke()
                                }
                            }
                        }
                    }
                }
            }

            // Crosshair at center
            Item {
                anchors.centerIn:parent; width:56; height:56
                Rectangle{anchors.centerIn:parent;width:56;height:2;color:"#00e5ff"}
                Rectangle{anchors.centerIn:parent;width:2;height:56;color:"#00e5ff"}
                Rectangle{anchors.centerIn:parent;width:10;height:10;radius:5;color:"#00e5ff";border.color:"#fff";border.width:1}
            }

            // Top bar
            Rectangle {
                anchors.top:parent.top; anchors.left:parent.left; anchors.right:parent.right
                height:52; color:"#cc000000"
                RowLayout {
                    anchors.fill:parent; anchors.leftMargin:12; anchors.rightMargin:12; spacing:8
                    Label { text:pickedVertices.length+"/4 顶点"; font.pixelSize:16; font.bold:true; color:pickedVertices.length===4?"#00ff88":"#00e5ff" }
                    Item{Layout.fillWidth:true}
                    CyberButton { text:"✓ 确定"; highlighted:true; Layout.preferredHeight:36; onClicked:capturePoint() }
                    CyberButton { text:"✕ 关闭"; Layout.preferredHeight:36; Material.accent:Material.Red; onClicked:{pickedVertices=[];drawDialog.close()} }
                }
            }

            // Undo bar
            Rectangle {
                anchors.bottom:parent.bottom; anchors.horizontalCenter:parent.horizontalCenter
                anchors.bottomMargin:16; width:undoRow.width+24; height:40; radius:20
                color:"#cc0a0e1a"; visible:pickedVertices.length>0
                RowLayout {
                    id:undoRow; anchors.centerIn:parent; spacing:6
                    CyberButton { text:"↩ 撤销"; Layout.preferredHeight:30; onClicked:{if(pickedVertices.length>0){pickedVertices.pop();mapImg.children[0].requestPaint()}} }
                    Label { text:"← 移动地图 → 点确定"; font.pixelSize:10; color:"#80cbc4" }
                }
            }

            // Type picker (after 4 points)
            Rectangle {
                anchors.centerIn:parent; width:300; height:typeCol.implicitHeight+32; radius:12
                color:"#ee0b101f"; border.color:"#00e5ff"; border.width:2
                visible:pickedVertices.length===4
                ColumnLayout {
                    id:typeCol
                    anchors.left:parent.left; anchors.right:parent.right
                    anchors.leftMargin:16; anchors.rightMargin:16; anchors.topMargin:16; spacing:10
                    Label { text:"保存为哪种区域?"; font.pixelSize:16; font.bold:true; color:"#00e5ff"; Layout.alignment:Qt.AlignHCenter }
                    Label { text:"P1→P4 形成四边形"; font.pixelSize:11; color:"#607d8b"; Layout.alignment:Qt.AlignHCenter }
                    CyberButton { text:"▣ 虚拟墙 (obstacles)"; Layout.fillWidth:true; highlighted:true; onClicked:saveQuad("obstacles") }
                    CyberButton { text:"▣ 减速带 (decelerations)"; Layout.fillWidth:true; onClicked:saveQuad("decelerations") }
                    CyberButton { text:"▣ 斜坡 (slopes)"; Layout.fillWidth:true; onClicked:saveQuad("slopes") }
                    CyberButton { text:"▣ 窄道 (displays)"; Layout.fillWidth:true; onClicked:saveQuad("displays") }
                    CyberButton { text:"✕ 取消"; Layout.fillWidth:true; Material.accent:Material.Red; onClicked:{pickedVertices=[];drawDialog.close()} }
                }
            }
        }
    }

    function capturePoint(){
        if(!flick||!mapImg)return
        var cx=flick.contentX+flick.width/2
        var cy=flick.contentY+flick.height/2
        var ix=cx/mapImg.scale
        var iy=cy/mapImg.scale
        if(ix<0||iy<0||ix>mapImg.width||iy>mapImg.height)return
        pickedVertices.push({ix:ix,iy:iy})
        mapImg.children[0].requestPaint()
    }

    function saveQuad(type){
        var pts=[]
        for(var i=0;i<pickedVertices.length;i++){
            pts.push({x:Math.round(pickedVertices[i].ix/mapImg.implicitWidth*mapGridW),y:Math.round(pickedVertices[i].iy/mapImg.implicitHeight*mapGridH)})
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
