# AGV 导航项目 — AI 协作编程经验总结

> 项目：Qt6 QML Android 应用，连接机器人 HTTP API + 树莓派控制中心，实现建图/导航/任务链/视频/喊话
> 日期：2026-05-20

---

## 一、构建环境

| 组件 | 版本/路径 |
|------|----------|
| Qt | 6.8.3, `/home/cedar/Qt/6.8.3/` |
| 桌面 qmake | `gcc_64/bin/qmake6` |
| Android 工具链 | `android_arm64_v8a/` |
| NDK (传入) | r27c, `/home/cedar/Android/Sdk/ndk/android-ndk-r27c` |
| NDK (实际) | Qt mkspecs 解析为 NDK 25.2.9519653（见 §二 注意事项） |
| JDK | OpenJDK 17 |
| 构建命令 | `qmake6 -qtconf android_arm64_v8a/bin/target_qt.conf -spec android-clang` |
| QML 预编译 | `CONFIG += qtquickcompiler`（生成 qmlcache_loader.cpp + qrc_resources_qmlcache.cpp） |
| 设备 | 小米平板, `adb -s 1c7d8049` |

---

## 二、Qt5 和 Qt6 关键区别

| 问题 | Qt5 写法 | Qt6 修正 |
|------|---------|---------|
| 模块引用 | `QT += quickwidgets` | `QT += widgets` + `QQuickWidget` |
| MOC 生成 | 自动 | 有时需手动 `moc` |
| Content-Type | Qt5 宽松 | Qt6 严格，**空 body 不能设 `Content-Type: application/json`** |
| QML Map 组件 | `import QtLocation 5.15` | `import QtLocation 6.8` + `import QtPositioning 6.8` |
| QML import 版本号 | QtQuick 2.x / Controls 2.x | Qt 6.8 中仍可用 `import QtQuick 2.15`，无需改 6.x；但 Positioning 必须用 6.8 |

### NDK 版本不一致注意事项

qmake 命令传入 `ANDROID_NDK_ROOT=.../android-ndk-r27c`，但 Qt 6.8.3 android_arm64_v8a 的 mkspecs 内部配置将 NDK 解析为 `25.2.9519653`。查看生成的 Makefile 可确认实际链接的 NDK 路径。当前编译正常，但升级 Qt 或 NDK 时需注意版本对齐。

---

## 三、API 调试经验（关键教训）

### 3.1 测试先行原则

**永远先用 curl 在 PC 上测试 API，再写代码！** 顺序：

```bash
# 1. 测试每个 API 的 HTTP 方法和返回格式
curl -v "http://192.168.1.102:8888/yhs-robot/cmd/begin_map?map_name=test" \
  -H "Authorization: Bearer $TOKEN"

# 2. 逐个验证参数
# 3. 确认后再写 C++ 代码
```

### 3.2 本次踩过的坑

| # | 现象 | 根因 | 发现方法 |
|---|------|------|---------|
| 1 | HTTP 400 | 空 body + `Content-Type: application/json` | `curl -v` 对比有无 Content-Type |
| 2 | HTTP 401 | 缺少 `Bearer ` 前缀 | `curl` 逐格式测试 |
| 3 | HTTP 405 | `async_stop_scan_map` 用了 POST，实际要 GET | `curl -X GET` vs `curl -X POST` |
| 4 | 图片不显示 | `file://` URL 在 Android 不可用 | 查阅 Qt Android 文档 |
| 5 | qDebug 无输出 | Release 版 `-DQT_NO_DEBUG` 编译掉了 qDebug | 用 `qWarning()` 或 `__android_log_print` |

### 3.3 curl 对比技巧

```bash
# 快速对比法：并列运行两个 curl
curl -s -w "HTTP:%{http_code}" -H "Authorization: Bearer $TOKEN" \
  http://192.168.1.102:8888/yhs-robot/cmd/async_stop_scan_map    # GET

curl -s -w "HTTP:%{http_code}" -X POST -H "Authorization: Bearer $TOKEN" -d "" \
  http://192.168.1.102:8888/yhs-robot/cmd/async_stop_scan_map    # POST → 405!
```

---

## 四、Android 特定问题

### 4.1 图片显示：用 `data:` URI 而非文件路径

**❌ 错误做法：**
```cpp
// 写文件再用 file:// URL → Android 沙箱限制，QML 无法访问
QFile f(path); f.write(pngData); f.close();
m_mapImageUrl = "file://" + path;
```

**✅ 正确做法：**
```cpp
// 直接用 data: URI，无需文件 I/O
QString b64 = jsonObj["data"].toString();  // 或 jsonObj["py/b64"]
m_mapImageUrl = "data:image/png;base64," + b64;
```

QML 中：
```qml
Image { source: robotAPI.mapImageUrl }  // data:image/png;base64,iVBOR...
```

### 4.2 Qt Android 日志

`qDebug()` 在 Release 模式（`-DQT_NO_DEBUG`）会被**完全移除**。调试时用：
```cpp
// 方案1: qWarning 始终输出
qWarning() << "debug info";

// 方案2: Android 原生日志
#include <android/log.h>
__android_log_print(ANDROID_LOG_INFO, "AGVNav", "msg: %s", str);
```

### 4.3 adb 断连

设备频繁断开时：
```bash
adb kill-server && sleep 1 && adb devices  # 重启 adb 服务
```

---

## 五、Qt C++ 编码规范提醒

### 5.0 QAtomicInt 析构安全模式

本项目 `MjpegStreamer`、`AudioStreamer`、`PiAPI` 都使用 `QAtomicInt m_alive{1}` 防止析构时的 use-after-free：

```cpp
// 头文件
QAtomicInt m_alive{1};

// 析构函数
~MjpegStreamer() {
    m_alive.storeRelaxed(0);  // 标记为已销毁
    stop();
}

// 回调中检查
void onReadyRead() {
    if (!m_alive.loadRelaxed()) return;  // 对象已析构，放弃处理
    // ...
}
```

### 5.1 QNetworkRequest 设置

```cpp
QNetworkRequest req(url);
// ✅ Token 认证
req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
// ✅ POST 有 body 时设 Content-Type
req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
// ❌ POST 空 body / GET 请求不要设 Content-Type（会 400）
```

### 5.2 JSON 解析防御性编程

```cpp
// 服务器返回 data 可能是对象也可能是字符串，都要处理
QString tok = obj.value("data").toString();      // 先当字符串
if (tok.isEmpty())
    tok = obj.value("data").toObject().value("token").toString(); // 再当对象
```

### 5.3 QML Image 缓存

```qml
Image {
    cache: false        // 关闭缓存，否则同一 URL 不会重载
    source: url + "?t=" + Date.now()  // 或用时间戳强制刷新
}
```

---

### 5.4 PiAPI HTTP 辅助方法模式

将 GET/POST 请求封装为带回调的辅助方法，避免代码重复：

```cpp
void PiAPI::sendGet(const QString &path, std::function<void(QJsonObject)> cb) {
    QNetworkRequest req(QUrl(m_baseUrl + path));
    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, cb]() {
        if (!m_alive.loadRelaxed()) { reply->deleteLater(); return; }
        QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object();
        cb(obj);
        reply->deleteLater();
    });
}

void PiAPI::sendPost(const QString &path, const QJsonObject &body,
                     std::function<void(QJsonObject)> cb) {
    QNetworkRequest req(QUrl(m_baseUrl + path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson());
    // ...同上
}
```

### 5.5 UserManager QSettings 内联模式

简单类可直接在头文件中内联实现，无需单独的 .cpp 文件：

```cpp
class UserManager : public QObject {
    Q_OBJECT
public:
    explicit UserManager(QObject *parent = nullptr)
        : QObject(parent), m_settings("AGVNav", "Users") {}

    Q_INVOKABLE bool login(const QString &username, const QString &password) {
        return m_settings.value("user_" + username).toString() == password;
    }
    // ...
private:
    QSettings m_settings;
};
```

> 注意：密码明文存储在 QSettings 中，生产环境应使用哈希。

---

## 六、编译部署一键命令

```bash
cd /home/cedar/anzhuo/anzhuodaohang && \
/home/cedar/Qt/6.8.3/gcc_64/bin/qmake6 -o Makefile AGVNav.pro \
  -qtconf /home/cedar/Qt/6.8.3/android_arm64_v8a/bin/target_qt.conf \
  -spec android-clang \
  ANDROID_NDK_ROOT=/home/cedar/Android/Sdk/ndk/android-ndk-r27c && \
make -j$(nproc) && \
cp libAGVNav_arm64-v8a.so android-build/libs/arm64-v8a/ && \
/home/cedar/Qt/6.8.3/gcc_64/bin/androiddeployqt \
  --input android-AGVNav-deployment-settings.json \
  --output android-build \
  --android-platform android-36 \
  --jdk /usr/lib/jvm/java-17-openjdk-amd64 && \
adb install -r android-build/build/outputs/apk/debug/android-build-debug.apk && \
adb shell am start -n com.agv.navigator/org.qtproject.qt.android.bindings.QtActivity
```

---

## 七、机器人 API 速查

| 功能 | 方法 | URL |
|------|------|-----|
| 登录 | POST | `/yhs-robot/auth/token` |
| 状态 | GET | `/yhs-robot/real_time_data/robot_hardware_status` |
| GPS | GET | `/yhs-robot/real_time_data/gps` |
| 开始建图 | POST | `/yhs-robot/cmd/begin_map?map_name=?` |
| 实时建图PNG | GET | `/yhs-robot/real_time_data/file_map` → JSON `data["py/b64"]` |
| 停止保存 | GET | `/yhs-robot/cmd/async_stop_scan_map` |
| 取消不保存 | GET | `/yhs-robot/cmd/cancel_scan_map` |
| 地图PNG | GET | `/yhs-robot/data/get_map_png?map_name=?` → JSON `data` |
| 地图列表 | GET | `/yhs-robot/data/list_maps` |
| 查询当前地图 | GET | `/yhs-robot/cmd/use_map` |
| 切换地图 | POST | `/yhs-robot/cmd/use_map?map_name=?` |
| 删除地图 | POST | `/yhs-robot/cmd/delete_map?map_name=?` |
| 获取特殊区域 | GET | `/yhs-robot/obstacle?map_name=?` |
| 设置特殊区域 | POST | `/yhs-robot/obstacle?map_name=?` (JSON body) |
| 原图编辑 | POST | `/yhs-robot/cmd/edit_map?map_name=?` (JSON array) |
| 机器人移动 | POST | `/yhs-robot/cmd/robot_move` (循环>10Hz, JSON body `{speed:{linearSpeed,slip_angle,angularSpeed}}`) |
| 实时速度 | GET | `/yhs-robot/real_time_data/angular_linear` → `{linear:{x,y,z}, angular:{x,y,z}, angle}` |

---

## 八、给 AI 编程的提示词建议

1. **先测试 API**：「先用 curl 测试这个 API 的所有 HTTP 方法，确认返回格式后再改代码」
2. **对比调试**：「用 curl 精确模拟 Qt 代码发出的请求，对比差异」
3. **Android 特殊说明**：「在 Android 上运行，file:// 路径可能不可用，优先用内存方案」
4. **指名框架版本**：「使用 Qt 6.8.3 + QML + Material style，不要用 Qt5 写法」
5. **逐步排查**：「先加日志定位失败点，不要猜原因」
6. **提供上下文**：「附上关键文件内容，尤其是 .pro、CMakeLists.txt、build.gradle」
7. **NDK 版本**：「检查 Makefile 中实际链接的 NDK 路径，可能与传入的 ANDROID_NDK_ROOT 不一致」
8. **跨线程安全**：「QNetworkReply 回调可能在网络线程执行，QML 属性更新需确保线程安全」

---

## 九、QML 地图编辑器踩坑记录

### 9.1 Flickable vs ScrollView — 滚动可靠性

**❌ Flickable**：在 Android 上极易被 `PinchArea`、`MultiPointTouchArea`、`MouseArea` 拦截触摸事件，导致无法滚动。

**✅ ScrollView**：Android 原生滚动，不受触摸事件拦截影响。

```qml
// ✅ 推荐：ScrollView 用于图片浏览
ScrollView {
    id: scrollView
    contentWidth: img.implicitWidth * zoom
    contentHeight: img.implicitHeight * zoom
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff  // 隐藏滚动条
    ScrollBar.vertical.policy: ScrollBar.AlwaysOff

    Image { id: img; width: implicitWidth * zoom; ... }
}
```

### 9.2 PinchArea 会拦截单指事件！

**核心问题**：`PinchArea` 放在 `Flickable` 内部或外部都会吃掉单指触摸，导致 Flickable 无法滚动。

**解决方案**：放弃 PinchArea，用 Slider + 按钮控制缩放。

```qml
// ✅ Slider 缩放，100% 可靠
Slider { id: zoomSlider; from: 0.3; to: 5.0; value: 1.0 }
Image { width: implicitWidth * zoomSlider.value }
```

### 9.3 Canvas 坐标缩放

当 Image 被缩放到 `implicitWidth * zoom` 时，Canvas 内的绘制坐标也需要乘以 `zoom`：

```qml
Image {
    width: implicitWidth * zoomSlider.value
    Canvas {
        onPaint: {
            // 顶点坐标存在原始尺寸，绘制时需乘 zoom
            ctx.arc(vertex.x * zoomSlider.value, vertex.y * zoomSlider.value, 10, ...)
        }
    }
}
```

### 9.4 ColumnLayout 内不能居中浮层

**❌ 错误**：在 `ColumnLayout` 内部放 `anchors.centerIn: parent` 的浮层——ColumnLayout 会按流式布局排列它，`anchors` 被忽略。

**✅ 正确**：浮层放在 ColumnLayout 的同级 Item 内，用 `z` 提升层级：

```qml
Item {
    anchors.fill: parent
    ColumnLayout { ... }              // 主界面
    Rectangle {                       // 浮层 overlay
        anchors.centerIn: parent
        z: 100; visible: condition
    }
}
```

### 9.5 QML 括号匹配验证

QML 文件复杂时，用 Python 快速检查括号是否匹配：

```bash
python3 -c "
with open('file.qml') as f: c=f.read()
d=c.count('{')-c.count('}')
print('OK' if d==0 else f'Missing {d} braces')
"
```

### 9.6 data: URI 图片的 implicitWidth 时序问题

`Image { source: "data:image/png;base64,..." }` 加载是**异步**的。访问 `implicitWidth` 时可能为 0。

**❌ 错误**：在图片加载完成前用 `implicitWidth` 做边界检查——始终为 0，条件恒假/恒真。

**✅ 正确**：只在 `onStatusChanged: Image.Ready` 后使用，或加 `implicitWidth > 0` 守卫。

### 9.7 Dialog 定位

**❌** `anchors.centerIn: parent` — Dialog 挂载在 Overlay 上，parent 不是可视区域。

**✅** 不设 anchors，Dialog 自动居中。或设固定 `width/height`。

### 9.8 两步分离设计模式

将「采集顶点」和「发送 API」分离到不同步骤：

```
步骤1：弹窗 → 取4个顶点 → 点"完成"关闭
步骤2：主页出现「发送区域」→ 选类型 → 发送 API
```

好处：用户可以先确认坐标再决定是否发送，降低误操作。

---

## 十、离线瓦片经验（OSM / 高德）

### 10.1 中国大陆瓦片源选择

| 源 | 地址 | 国内访问 |
|----|------|---------|
| OSM 官方 | `tile.openstreetmap.org` | ❌ 被墙 |
| OSM Germany | `tile.openstreetmap.de` | ✅ 可用 |
| 高德 | `webrd0{s}.is.autonavi.com` | ✅ 极快 |

### 10.2 Qt OSM Plugin 配置本地 Provider

```qml
Plugin {
    name: "osm"
    PluginParameter {
        name: "osm.mapping.providersrepository.address"
        value: "qrc:/osm_providers.json"  // 本地 JSON，不来联网获取
    }
    PluginParameter { name: "osm.mapping.cache.disk.size"; value: "209715200" }
}
```

`osm_providers.json` 格式：
```json
[{
    "providerName": "amap",
    "urlTemplate": "https://webrd0{s}.is.autonavi.com/appmaptile?...&x={x}&y={y}&z={z}",
    "subdomain": ["1","2","3","4"],
    "maximumZoomLevel": 18, "minimumZoomLevel": 1, "tileSize": 256
}]
```

> 注意：字段名是 `subdomain`（单数），不是 `subdomains`。`qrc:/` 路径需要将 JSON 加入 `.qrc` 资源文件。

---

## 十一、手动摇杆 + 高频 API 经验

### 11.1 摇杆 → 速度映射

```qml
// 摇杆输出 –1~1: joyX(左右), joyY(上下)
// 映射到机器人速度:
var linearSpeed  = Math.abs(joyY) * maxLinear * sign(joyY)  // m/s
var angularSpeed = joyX * maxAngular                         // rad/s
var slipAngle    = joyX * 1.0                                // rad
robotAPI.startMove(linearSpeed, slipAngle, angularSpeed)
```

### 11.2 高频循环发送（>10Hz）

机器人移动指令需要持续发送。用 `QTimer` 80ms 间隔 (~12.5Hz)：

```cpp
void RobotAPI::startMove(double ls, double sa, double as) {
    // 存储参数，定时器循环发送
    m_linearSpeed = ls; m_slipAngle = sa; m_angularSpeed = as;
    if (!m_moveTimer) {
        m_moveTimer = new QTimer(this);
        m_moveTimer->setInterval(80);  // 12.5Hz
        connect(m_moveTimer, &QTimer::timeout, this, [this]() {
            // 构造 JSON body 并 POST
            QJsonObject body, speed;
            speed["linearSpeed"] = m_linearSpeed;
            speed["slip_angle"] = m_slipAngle;
            speed["angularSpeed"] = m_angularSpeed;
            body["speed"] = speed;
            // POST to /cmd/robot_move ...
        });
    }
    m_moveTimer->start();
}
```

### 11.3 安全开关模式

摇杆控制必须包含**启用/禁用开关**：

- 禁用时：摇杆灰化不可操作，MouseArea `enabled: false`
- 启用时：松开摇杆自动发送零速停止，防止机器人失控
- 限幅滑块：线速度 (0.1~2.0 m/s) / 角速度 (0.1~3.14 rad/s) 可调上限

### 11.4 指令速度 vs 实际速度

摇杆页面同时显示两个速度：
- **指令速度**（🎮）= 摇杆位置 × 限幅值 — 预期值
- **实际速度**（▸/↻）= `robotAPI.linearVelX` / `angularVelZ` — API 返回值

两者对比可判断机器人是否按预期响应。

---

## 十二、MJPEG 视频流 + QQuickPaintedItem

### 12.1 data: URI 方式闪烁严重

**❌ 方案1**：QML `Image { source: "data:image/jpeg;base64,..." }` — 每帧更新 data: URI 导致 QML Image 不断销毁/重建，闪烁严重。

**❌ 方案2**：双缓冲 Image（两个 Image 交替 visible）— 更严重，两帧交替反而更闪。

**✅ 方案3**：`QQuickPaintedItem` + QPainter 直接绘制 QImage — 彻底解决闪烁。

```cpp
class MjpegVideoItem : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(MjpegStreamer* streamer READ streamer WRITE setStreamer)
public:
    void paint(QPainter *painter) override {
        if (!m_streamer) return;
        QImage frame = m_streamer->lastFrame();
        if (frame.isNull()) return;
        // 居中等比绘制
        QRectF target = ...; // 计算居中区域
        painter->drawImage(target, frame);
    }
};
```

QML 注册：
```cpp
qmlRegisterType<MjpegVideoItem>("AGVNav", 1, 0, "MjpegVideoItem");
```

### 12.2 JPEG 分帧算法

MJPEG 流是连续的 `--boundary\r\n` 分隔的 JPEG 帧。最可靠的方式是直接找 JPEG 标记：

```cpp
void MjpegStreamer::parseFrame() {
    // 找 JPEG 起始标记 0xFF 0xD8
    int start = m_buffer.indexOf("\xFF\xD8");
    if (start < 0) { m_buffer.clear(); return; }
    // 找 JPEG 结束标记 0xFF 0xD9
    int end = m_buffer.indexOf("\xFF\xD9", start + 2);
    if (end < 0) return; // 帧不完整，等更多数据

    QByteArray jpeg = m_buffer.mid(start, end - start + 2);
    m_buffer.remove(0, end + 2);

    QImage frame;
    frame.loadFromData(jpeg, "JPEG");
    if (!frame.isNull()) {
        m_lastFrame = frame;
        emit frameReady();
    }
}
```

### 12.3 二次进入视频画面卡住

**问题**：首次进入编辑模式视频正常，退出后再次进入画面卡住。

**原因**：`mjpegStreamer.start()` 放在 `Component.onCompleted` 中，只执行一次。

**解决**：放在 `onModeChanged` 中，每次进入编辑/执行模式时重新启动：

```qml
onModeChanged: {
    if (mode === "edit") {
        mjpegStreamer.start()
    } else {
        mjpegStreamer.stop()
    }
}
```

### 12.4 MjpegStreamer 前向声明问题

**❌** `class MjpegStreamer;` 前向声明 → `is_complete<MjpegStreamer>` static_assert 编译错误。

**✅** 改为 `#include "src/mjpegstreamer.h"` 完整头文件。

---

## 十三、任务链系统踩坑

### 13.1 相机预置点方案

**问题**：到达导航点后，相机不移动到记录时的位置。

**原因**：只记录了 pan/tilt/zoom 数值，没有实际调用 API 让相机转到该位置。直接设 PTZ 原始值需要多步，不可靠。

**解决**：记录时保存预置点，执行时调用预置点：

```javascript
// 记录时
var presetIdx = taskItems.length + 1  // 1-based
piAPI.cameraPresetSet(presetIdx)      // 保存当前位置为预置点
item.cameraPresetIdx = presetIdx

// 执行时
piAPI.cameraPresetGoto(item.cameraPresetIdx)  // 一键恢复
```

### 13.2 灯光/雨刷状态追踪

**问题**：灯光状态没有记录，执行时无法恢复。

**原因**：PiAPI 没有追踪 lightOn/wiperOn 状态。

**解决**：在 `cameraPtz()` 方法中根据 action 更新内部状态：

```cpp
void PiAPI::cameraPtz(const QString &action) {
    sendGet(..., [this, action](QJsonObject obj) {
        if (action == "light_on")  { m_lightOn = true;  emit lightStatusChanged(); }
        if (action == "light_off") { m_lightOn = false; emit lightStatusChanged(); }
        if (action == "wiper_on")  { m_wiperOn = true;  emit wiperStatusChanged(); }
        if (action == "wiper_off") { m_wiperOn = false; emit wiperStatusChanged(); }
    });
}
```

### 13.3 循环任务执行

**问题**：勾选循环后只执行一轮就停止。

**原因**：`executeNextPoint()` 跑完所有点后直接 `executing = false`，没有处理循环。

**解决**：在 QML 端用 `currentLoop` / `totalLoops` 控制循环：

```javascript
function executeNextPoint() {
    currentExecIndex++
    if (currentExecIndex >= taskItems.length) {
        currentLoop++
        if (currentLoop < totalLoops) {
            currentExecIndex = 0  // 重新开始
        } else {
            executing = false     // 全部完成
            return
        }
    }
    // 每个单点任务不传 loop，由 App 端控制整体循环
    robotAPI.startTaskQueue(false, 1, ...)
}
```

### 13.4 任务链持久化

用 QSettings 保存/加载任务链 JSON：

```cpp
void RobotAPI::saveTaskChain(const QString &json) {
    QSettings settings("AGVNav", "AGVNav");
    settings.setValue("taskChainJson", json);
}
QString RobotAPI::loadTaskChain() const {
    QSettings settings("AGVNav", "AGVNav");
    return settings.value("taskChainJson", "").toString();
}
```

### 13.5 ComboBox QJSValue 警告

`robotAPI.mapList` (QVariantList) 直接赋给 ComboBox.model 会产生 QJSValue 警告。转为纯字符串数组：

```javascript
model: {
    var names = []
    for (var i = 0; i < robotAPI.mapList.length; i++) {
        var d = robotAPI.mapList[i]
        if (d instanceof Object) names.push(d.map_name || d.name || d.toString())
        else names.push(String(d))
    }
    return names
}
```

### 13.6 QJsonArray incomplete type

`#include <QJsonDocument>` 和 `#include <QJsonObject>` 不包含 QJsonArray。需单独添加：

```cpp
#include <QJsonArray>
```

---

## 十四、WebSocket PCM 音频流

### 14.1 架构

```
Android 麦克风 → QAudioSource (44100Hz 16bit mono S16_LE)
    → AudioStreamer (C++)
    → QWebSocket binaryMessage → ws://192.168.1.104:5003/ws
    → 树莓派 ALSA aplay → USB 扬声器
```

### 14.2 喊话弹窗交互（按钮切换）

使用 toggle 按钮模式，点击"开始喊话"/"停止喊话"切换，不再用按住模式：

```qml
MouseArea {
    onClicked: {
        if (audioStreamer.streaming) {
            audioStreamer.stop()
        } else {
            if (shoutDialog.selectedDeviceId)
                piAPI.selectAudioDevice(shoutDialog.selectedDeviceId)
            startDelayTimer.start()  // 等设备选择HTTP响应后再启动音频
        }
    }
}

Timer { id: startDelayTimer; interval: 300; onTriggered: audioStreamer.start() }
```

### 14.3 树莓派音频设备选择（动态获取）

不再硬编码 `plughw:3,0`，打开喊话弹窗时动态获取设备列表：

```javascript
onOpened: piAPI.fetchAudioDevices()

Connections {
    target: piAPI
    function onAudioDevicesResult(devices, current) {
        // 自动选 USB 设备，或当前播放设备，或第一个设备
    }
}
```

ComboBox 显示设备列表，用户手动选择或自动选中。

### 14.4 Android 运行时麦克风权限（Qt 6.5+ API）

**❌ 错误做法**：只声明 Manifest 权限，不做运行时请求——Android 6+ 上麦克风静默失败。

**✅ 正确做法**：使用 Qt 6.5+ 的 `QMicrophonePermission` + `qApp->requestPermission()`：

```cpp
#include <QPermissions>
#include <QCoreApplication>

// 检查权限
auto status = qApp->checkPermission(QMicrophonePermission{});
if (status == Qt::PermissionStatus::Granted) { /* OK */ }
else if (status == Qt::PermissionStatus::Undetermined) {
    // 请求权限，弹出系统对话框
    qApp->requestPermission(QMicrophonePermission{}, this,
        [this](const QPermission &perm) {
            if (perm.status() == Qt::PermissionStatus::Granted) { /* OK */ }
            else { /* 用户拒绝 */ }
        });
}
```

**关键点**：
- `qApp->` 而非 `QCoreApplication::` — 这是成员函数，不是静态函数
- 需 `#include <QCoreApplication>` + `#include <QPermissions>`
- `checkPermission` 返回 `Qt::PermissionStatus` 枚举，不能 switch 到 int
- 也可通过 adb 预授权测试：`adb shell pm grant com.agv.navigator android.permission.RECORD_AUDIO`

### 14.5 设备选择与音频启动的时序

**问题**：`piAPI.selectAudioDevice()` 是异步 HTTP 请求，如果紧接着 `audioStreamer.start()`，PCM 数据到达树莓派时播放设备可能未就绪，导致 WebSocket 连上但无声音。

**解决**：先选设备，等 300ms 再启动音频：

```qml
piAPI.selectAudioDevice(deviceId)
startDelayTimer.start()  // interval: 300
// Timer onTriggered → audioStreamer.start()
```

---

## 十四B、QML UI 优化经验

### 14B.1 电池图标：填充条表示电量

将纯文本 `BAT XX%` 替换为带填充条的电池图标，填充宽度 = 电量百分比：

```qml
Rectangle {
    width: 28; height: 14; radius: 2
    color: "transparent"
    border.width: 1.5
    border.color: batteryPercentage > 20 ? "#76ff03" : "#ff3366"

    // 电池头凸起
    Rectangle {
        anchors.left: parent.right; anchors.leftMargin: -1
        anchors.verticalCenter: parent.verticalCenter
        width: 2; height: 5; radius: 1
        color: parent.border.color
    }

    // 填充 = 电量百分比
    Rectangle {
        anchors.left: parent.left; anchors.leftMargin: 2
        width: Math.max(0, (parent.width - 4) * Math.min(batteryPercentage, 100) / 100)
        height: parent.height - 4; radius: 1
        color: batteryPercentage > 20 ? "#76ff03" : "#ff3366"
        Behavior on width { NumberAnimation { duration: 500; easing.type: Easing.OutCubic } }
    }
}
```

充电时文字前加 ⚡ 标识：`(robotAPI.charge ? "⚡" : "") + batteryPercentage + "%"`

### 14B.2 SwipeView 禁止滑动切换

SwipeView 默认支持左右滑动切页，但容易误触。改为只能点击 TabBar 切换：

```qml
SwipeView {
    interactive: false  // 禁止滑动切换，只能通过 TabBar 点击
}
```

### 14B.3 喊话弹窗布局优化

弹窗内控件按功能分区，标签统一宽度左对齐：

```
┌─ 麦克风状态条（绿/红 + 授权按钮） ─┐
│ 播放设备  [ComboBox ▾]              │
│       [▶ 开始喊话 / ■ 停止喊话]     │
│ 音量      ═══════════════○ 80%      │
└─────────────────────────────────────┘
```

---

## 十五、AGVNav.pro 模块依赖

```
QT += core gui quick quickcontrols2 widgets network location positioning multimedia websockets webview
```

新增模块说明：
- `multimedia` — QAudioSource 麦克风采集
- `websockets` — QWebSocket PCM 推送
- `webview` — Qt WebView 加载高德地图 JS API

---

## 十六、高德地图 WebView 方案

### 16.1 为何放弃 Qt Location OSM

Qt Location 的 OSM 插件在中国大陆瓦片加载不稳定，高德/OSM Germany 瓦片源经常超时。改用高德地图 JS API v2.0 通过 WebView 加载，国内访问极快且功能丰富。

### 16.2 WebView loadHtml 内联方案

**❌ 加载外部 URL**：`WebView.url = "file:///android_asset/map.html"` — Android 路径复杂，跨域问题多。

**✅ loadHtml 内联**：在 QML 中拼接 HTML 字符串，`WebView.loadHtml(html)` 一次性加载：

```javascript
Component.onCompleted: {
    var html = '<!DOCTYPE html><html><head>...'
        + '<script>window._AMapSecurityConfig={securityJsCode:"xxx"};</script>'
        + '<script src="https://webapi.amap.com/maps?v=2.0&key=xxx"></script>'
        + '<script>var map=new AMap.Map("container",{...});</script>'
        + '</head><body><div id="container"></div></body></html>'
    mapView.loadHtml(html)
}
```

### 16.3 Android WebView 层级问题（重要！）

**核心坑**：Android 上 `WebView` 是原生控件，渲染层级**永远在 QML 场景之上**。`z` 属性、声明顺序都无法让 QML 控件覆盖在 WebView 上方。

**❌ 尝试过但无效的方案**：
- `z: 100` 在 WebView 兄弟节点上 — 无效
- 把控件声明放在 WebView 之后 — 无效
- 用 `Item` 包裹控件 + 高 z 值 — 无效

**✅ 正确方案**：将控件放在 WebView **几何范围之外**的独立 QML 区域：

```qml
Rectangle { id: topBar; anchors.top: parent.top; height: 44 }     // 纯 QML
WebView { anchors.top: topBar.bottom; anchors.bottom: bottomBar.top }  // 中间
Rectangle { id: bottomBar; anchors.bottom: parent.bottom; height: 48 } // 纯 QML
```

控件不在 WebView 上方，而在 WebView 上方/下方的纯 QML 区域中。

### 16.4 QML ↔ WebView JS 交互

QML 通过 `runJavaScript()` 调用 WebView 内的 JS 函数：

```javascript
// QML 端
mapView.runJavaScript("setCenter(" + lat + "," + lon + ")")
mapView.runJavaScript("updateMarker('robot'," + lat + "," + lon + ")")

// WebView 内 JS
function setCenter(lat, lon) { map.setCenter([lon, lat]); }
function updateMarker(id, lat, lon) { /* ... */ }
```

注意：`runJavaScript()` 是异步的，不能依赖返回值。

### 16.5 PositionSource 获取平板 GPS

使用 Qt Positioning 的 `PositionSource` 获取设备本机 GPS，Android 需运行时位置权限：

```qml
PositionSource {
    updateInterval: 1000  // 1s 刷新
    active: true
    onPositionChanged: {
        var c = position.coordinate
        if (c.isValid) { deviceLat = c.latitude; deviceLon = c.longitude }
    }
}
```

main.cpp 启动时请求位置权限：

```cpp
auto locStatus = qApp->checkPermission(QLocationPermission{});
if (locStatus == Qt::PermissionStatus::Undetermined)
    qApp->requestPermission(QLocationPermission{}, &app, [](const QPermission &){});
```

adb 预授权：`adb shell pm grant com.agv.navigator android.permission.ACCESS_FINE_LOCATION`

---

## 十七、连接流程改造

### 17.1 不再强制连接

原设计：App 启动时 `Component.onCompleted` 自动弹出连接对话框，`closePolicy: Popup.NoAutoClose`，不连接就无法使用。

改为：Header 未连接时显示红色指示灯 + "连接"按钮，点击才弹出连接对话框，用户可以不连接就浏览 App。

```qml
CyberButton {
    visible: !robotAPI.connected
    text: "连接"
    onClicked: connectDialog.open()
}
```

连接对话框也改为可关闭（去掉 `closePolicy: Popup.NoAutoClose`），用户可以取消返回。

---

## 十八、QML 预编译 (qtquickcompiler) 文件说明

`.pro` 中 `CONFIG += qtquickcompiler` 会在编译时自动生成以下文件，**不要手动编辑**：

| 文件 | 作用 |
|------|------|
| `qmlcache_loader.cpp` | QML 缓存加载器入口 |
| `qrc_resources_qmlcache.cpp` | QML 预编译字节码资源 |
| `resources_qmlcache.qrc` | 预编译缓存的资源清单 |
| `qml_*.cpp` (15 个) | 每个 .qml 文件对应的预编译 C++ |
| `moc_*.cpp` (9 个) | 自动生成的 MOC 文件（对应 9 个 QObject 子类） |

重新 qmake 后这些文件会重新生成。如果 QML 修改后不生效，执行 `make clean && make`。

---

## 十九、main.cpp 信号连接模式

本项目在 main.cpp 中完成的信号连接（而非在各自的构造函数中），便于统一管理：

```cpp
// 路径规划 → AGV 控制器
QObject::connect(&navEngine, &NavigationEngine::pathGenerated,
                 &agvController, &AGVController::onPathReceived);

// AGV 位置 → 地图模型 + 导航引擎 (一对多)
QObject::connect(&agvController, &AGVController::positionChanged,
                 &mapModel, &MapGridModel::updateAGVPosition);
QObject::connect(&agvController, &AGVController::positionChanged,
                 &navEngine, &NavigationEngine::onAGVPositionUpdated);

// App 前后台 → 暂停/恢复 API 轮询 (lambda 连接)
QObject::connect(&app, &QGuiApplication::applicationStateChanged,
                 [&robotAPI, &agvController](Qt::ApplicationState state) {
                     bool paused = (state != Qt::ApplicationActive);
                     robotAPI.setPaused(paused);
                     agvController.setPaused(paused);
                 });
```

所有 C++ 对象分配在栈上（main 函数作用域），通过 `setContextProperty` 暴露给 QML。QML 中直接通过全局名称访问（如 `robotAPI`、`piAPI`）。

---

## 九、小米电视 EA65 + Qt 6.11.0 踩坑记录

> 日期：2026-06-10，设备：小米电视 EA65 (Android 9, API 28, armeabi-v7a)

### 9.1 NDK 版本必须与 Qt 编译时一致

Qt 6.11.0 android_armv7 用 **NDK r27c** 编译，`ANDROID_NDK_ROOT` 必须指向 r27c：

```bash
export ANDROID_NDK_ROOT=/home/cedar/Android/Sdk/ndk/android-ndk-r27c
```

若错误使用 NDK 25.2，会报：
```
UnsatisfiedLinkError: cannot locate symbol "monotonic_buffer_resource"
referenced by "libQt6Core_armeabi-v7a.so"
```
因为 NDK 25.2 的 `libc++_shared.so` 缺少 C++17 `<memory_resource>` 相关符号。

### 9.2 Qt Quick Controls 在旧 Android TV 上可用

已验证 `Window` + `QtQuick.Controls` (Dialog, Button 等) 在小米电视 EA65 (Android 9 API 28) 上**可以正常渲染**。之前通过 `adb screencap` 截图看到的空白是截图工具未正确捕获 Window 表面的问题，并非实际渲染问题。

**正确的 QML 结构**：
```qml
import QtQuick
import QtQuick.Controls

Window {
    visible: true
    width: 1920; height: 1080
    color: "#FFFFFF"
    // Column, Text, Image, Dialog, Button 等均可正常使用
}
```

### 9.3 返回键处理 ⚠️ 关键

**❌ Window 上不能用 Keys！** `Keys.onBackPressed` 只能挂在 `Item` 及其子类上。`Window` 不是 `Item`，挂上去不会报错但完全不生效（日志会显示 `Could not attach Keys property to: QQuickWindowQmlImpl is not an Item`）。

**✅ 正确做法**：在 `Window` 内放一个全屏 `Item` 来接收按键：

```qml
Window {
    // ❌ 错误：Window 不能用 Keys
    // Keys.onBackPressed: { ... }

    // ✅ 正确：用 Item 接收按键
    Item {
        id: keyHandler
        anchors.fill: parent
        focus: true
        Keys.onBackPressed: (event) => {
            event.accepted = true
            // 处理返回逻辑
        }
    }
    // 主界面内容...
}
```

**配合自定义 Activity**：

Java 端仅需覆盖 `onBackPressed()` 为空（不调用 super），防止 Android 直接 finish()：

```java
public class YourTvActivity extends QtActivity {
    @Override
    public void onBackPressed() {
        // 不调用 super.onBackPressed()！
    }
}
```

### 9.4 CMake 中 target_link_libraries 和 qt_add_resources 顺序

`qt_add_resources()` 必须在 `qt_add_executable()` **之后**调用，否则报错 "XunJianTV is not a target"。

### 9.5 Android 日志调试 Release 版 Qt

Qt Release 模式下 `qDebug()` 被移除，需用 Android NDK 原生日志：

```cpp
#include <android/log.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MyTag", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MyTag", __VA_ARGS__)

// 查看日志
adb logcat -s MyTag:*
```

### 9.6 小米电视 ADB 断连处理

插拔 U 盘等操作可能导致 ADB 服务重启，需在电视端关闭再开启"ADB 调试"开关，然后重新 `adb connect`。
