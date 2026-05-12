# AGV 导航项目 — AI 协作编程经验总结

> 项目：Qt6 QML Android 应用，连接机器人 HTTP API，实现建图/导航/GPS定位
> 日期：2026-05-12

---

## 一、构建环境

| 组件 | 版本/路径 |
|------|----------|
| Qt | 6.8.3, `/home/cedar/Qt/6.8.3/` |
| 桌面 qmake | `gcc_64/bin/qmake6` |
| Android 工具链 | `android_arm64_v8a/` |
| NDK | r27c, `/home/cedar/Android/Sdk/ndk/android-ndk-r27c` |
| JDK | OpenJDK 17 |
| 构建命令 | `qmake6 -qtconf android_arm64_v8a/bin/target_qt.conf -spec android-clang` |
| 设备 | 小米平板, `adb -s 1c7d8049` |

---

## 二、Qt5 和 Qt6 关键区别

| 问题 | Qt5 写法 | Qt6 修正 |
|------|---------|---------|
| 模块引用 | `QT += quickwidgets` | `QT += widgets` + `QQuickWidget` |
| MOC 生成 | 自动 | 有时需手动 `moc` |
| Content-Type | Qt5 宽松 | Qt6 严格，**空 body 不能设 `Content-Type: application/json`** |
| QML Map 组件 | `import QtLocation 5.15` | `import QtLocation 6.8` + `import QtPositioning 6.8` |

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
