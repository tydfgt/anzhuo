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
| 当前地图 | GET | `/yhs-robot/cmd/use_map` |
| 删除地图 | POST | `/yhs-robot/cmd/delete_map?map_name=?` |

---

## 八、给 AI 编程的提示词建议

1. **先测试 API**：「先用 curl 测试这个 API 的所有 HTTP 方法，确认返回格式后再改代码」
2. **对比调试**：「用 curl 精确模拟 Qt 代码发出的请求，对比差异」
3. **Android 特殊说明**：「在 Android 上运行，file:// 路径可能不可用，优先用内存方案」
4. **指名框架版本**：「使用 Qt 6.8.3 + QML + Material style，不要用 Qt5 写法」
5. **逐步排查**：「先加日志定位失败点，不要猜原因」
6. **提供上下文**：「附上关键文件内容，尤其是 .pro、CMakeLists.txt、build.gradle」
