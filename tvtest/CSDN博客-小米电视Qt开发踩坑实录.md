# 小米电视 EA65 Qt 6.11 开发全攻略：从零到一的踩坑实录（7000字干货）

> 用 Qt 6.11 + QML + CMake 开发小米电视应用，历经闪退、白屏、构建失败、返回键失效、按钮导航失灵、焦点死锁、退出卡顿等九九八十一难，最终修成正果。本文记录完整开发流程、每一个坑的排查过程和最终解法，可作 Android TV Qt 开发参考手册。

---

## 一、背景

接到任务：在小米电视 EA65 上开发一个巡检机器人监测平台。基本需求：打开显示白色背景 + 标题 + Logo，按遥控器返回键弹出退出确认框。

开发方式：通过 WiFi ADB 连接电视进行远程开发调试。

**目标电视配置**：

| 项目 | 详情 |
|------|------|
| 型号 | MiTV-ASTP0（代号 mulan） |
| 系统 | Android 9 (API 28) |
| CPU | Amlogic Cortex-A35 ×4, ARMv7 架构 |
| GPU | Mali-G31, OpenGL ES 3.2 |
| 内存 | 1.5 GB RAM |
| 存储 | 4.5 GB /data |
| CPU 架构 | **armeabi-v7a（仅 32 位！不支持 arm64-v8a）** |
| 屏幕 | 1920×1080, 横屏, 320 dpi |
| 输入 | 纯遥控器（方向键 + 确认 + 返回），无触屏 |
| WiFi | Realtek RTL8723DU, 2.4GHz |

> ⚠️ **关键约束**：APK 只能编译 armeabi-v7a 单架构。所有依赖库必须有 32 位 ARM 版本。

**开发机环境**：

| 工具 | 版本 | 路径 |
|------|------|------|
| Qt | 6.11.0 | `~/Qt/6.11.0/`（预编译 android_armv7） |
| NDK | **r27c**（必须） | `~/Android/Sdk/ndk/android-ndk-r27c` |
| SDK | android-28, android-33 | `~/Android/Sdk/platforms/` |
| JDK | OpenJDK 17 | `/usr/lib/jvm/java-17-openjdk-amd64` |
| CMake | 3.22.1 | 系统默认 |
| ADB | 37.0.0 | `~/Android/Sdk/platform-tools/adb` |
| 代理 | Clash 127.0.0.1:7890 | Git + Gradle + SDK Manager 都需要 |

---

## 二、环境搭建与 ADB 连接

### 2.1 安装缺失的 SDK 平台

Qt 6.11.0 的 android_armv7 预编译包需要 NDK r27c。另外需要 SDK 平台至少 android-33（用于编译 Java 17 源码）：

```bash
# 安装 SDK 平台（需要代理）
sdkmanager --proxy=http --proxy_host=127.0.0.1 --proxy_port=7890 \
  "platforms;android-28" "platforms;android-33"

# 确认 NDK 版本
export ANDROID_NDK_ROOT=~/Android/Sdk/ndk/android-ndk-r27c
```

### 2.2 配置 Gradle 代理

Gradle 构建时需下载依赖，不走系统代理会超时：

```bash
cat > ~/.gradle/gradle.properties << 'EOF'
systemProp.http.proxyHost=127.0.0.1
systemProp.http.proxyPort=7890
systemProp.https.proxyHost=127.0.0.1
systemProp.https.proxyPort=7890
EOF
```

### 2.3 ADB WiFi 连接电视

```bash
# 1. 电视端：设置 → 关于 → 连续点「产品型号」7次 → 开启开发者选项
# 2. 电视端：设置 → 账号与安全 → ADB调试 → 开启
# 3. 电脑端连接
adb connect <TV_IP>:5555
# 首次连接会在电视上弹出授权框，勾选「一律允许」后点确定

# 验证
adb -s <TV_IP>:5555 shell getprop ro.product.model
# 输出：MiTV-ASTP0
```

**断连处理**：插拔 U 盘等操作会导致电视 ADB 服务重启，需电视端重新开关 ADB 调试，再 `adb connect`。

---

## 三、完整项目结构

```
tvtest/
├── CMakeLists.txt                 # Qt6 CMake 项目配置
├── main.cpp                       # C++ 入口（含 FastQuit JNI 退出 + QML 错误捕获）
├── main.qml                       # QML 界面（Window + Item 按键 + Rectangle 弹窗）
├── hengbanlogo.png                # Logo 资源（3428×737 PNG）
├── debug.keystore                 # 调试签名密钥（alias=debug, pass=android）
├── XunJianTV.apk                  # 最终签名好的安装包（约 20MB）
├── build/                         # CMake 构建输出（自动生成）
└── android/                       # Android 原生配置
    ├── AndroidManifest.xml        # 使用自定义 Activity，声明 TV 特征
    ├── res/                       # 图标、主题、字符串资源
    │   ├── drawable/icon.png
    │   └── values/{strings,themes}.xml
    └── src/com/cedar/xunjiantv/
        └── XunJianTvActivity.java # 自定义 Activity（关键！）
```

### 3.1 CMakeLists.txt（关键配置）

```cmake
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)

qt_add_executable(XunJianTV MANUAL_FINALIZATION main.cpp)

# ⚠️ 资源必须在 qt_add_executable 之后，否则报 "not a target"
qt_add_resources(XunJianTV "qml_and_assets"
    PREFIX "/"
    FILES main.qml logo.png
)

target_link_libraries(XunJianTV PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)

# ⚠️ Android 配置必须在 qt_finalize_executable 之前
if(ANDROID)
    set_target_properties(XunJianTV PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 28
    )
endif()
qt_finalize_executable(XunJianTV)
```

### 3.2 AndroidManifest.xml（要点）

- `android:name="com.xxx.XunJianTvActivity"` — 用自定义 Activity 替代默认的 `QtActivity`
- `android:software.leanback` + `android.hardware.touchscreen=false` — 声明为 TV 应用
- `LEANBACK_LAUNCHER` — 让应用出现在电视桌面的「应用」行

### 3.3 自定义 Activity（核心就 4 行）

```java
public class XunJianTvActivity extends QtActivity {
    @Override
    public void onBackPressed() {
        // 空实现！阻止 Android 直接 finish()
    }
}
```

### 3.4 main.cpp（关键代码）

```cpp
// 快速退出：绕过 Qt.quit() 的慢清理，直接调 Android finish()
class FastQuit : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE void quit() {
        QJniObject activity = QJniObject::callStaticObjectMethod(
            "org/qtproject/qt/android/QtNative", "activity",
            "()Landroid/app/Activity;");
        activity.callMethod<void>("finish");
        ::_exit(0);
    }
};
// 暴露给 QML: engine.rootContext()->setContextProperty("fastQuit", &fastQuit);

// 捕获 QML 加载错误（比 objectCreationFailed 更详细）
QObject::connect(&engine, &QQmlEngine::warnings, &app,
    [](const QList<QQmlError> &w) {
        for (const auto &e : w)
            LOGE("QML ERROR: %s", qPrintable(e.toString()));
    });
```
---

## 四、QML 界面（关键模式）

### 4.1 主界面布局

```qml
import QtQuick
import QtQuick.Controls  // 必须！

Window {
    width: 1920; height: 1080; color: "#FFFFFF"
    Component.onCompleted: keyHandler.forceActiveFocus()

    // ⚠️ 返回键必须用 Item 接，Window 不支持 Keys
    Item {
        id: keyHandler
        anchors.fill: parent
        Keys.onBackPressed: (event) => {
            event.accepted = true
            exitOverlay.visible = !exitOverlay.visible
        }
    }

    Column {  // 主内容：标题 + Logo
        anchors.centerIn: parent; spacing: 60
        Text { font.pixelSize: 52; font.weight: Font.Bold; ... }
        Image { source: "qrc:/logo.png"; width: 1000; ... }
    }
```

### 4.2 退出弹窗（纯 Rectangle，不用 Dialog）

```qml
    Rectangle {  // 半透明遮罩
        id: exitOverlay
        visible: false; z: 100
        anchors.fill: parent; color: "#80000000"

        Rectangle {  // 白色卡片
            id: card; focus: true; width: 560; height: 320
            anchors.centerIn: parent
            property int sel: 0  // 0=取消, 1=确定

            // 手动处理遥控器方向键
            Keys.onPressed: (event) => {
                if (event.key === Qt.Key_Left)  sel = 0
                if (event.key === Qt.Key_Right) sel = 1
                if (event.key === Qt.Key_Return) {
                    sel === 0 ? close() : fastQuit.quit()
                }
            }

            Row {  // 两个手写按钮
                spacing: 50
                Rectangle {  // 取消按钮
                    width: 160; height: 60
                    color: card.sel === 0 ? "blue" : "gray"   // 选中高亮
                    border.width: card.sel === 0 ? 4 : 1
                    Text { text: "取 消"; font.pixelSize: 28 }
                }
                Rectangle {  // 确定按钮
                    color: card.sel === 1 ? "darkred" : "red"
                    border.color: card.sel === 1 ? "yellow" : "darkred"
                    border.width: card.sel === 1 ? 4 : 1
                    Text { text: "确 定"; color: "white"; font.pixelSize: 28 }
                }
            }
        }
        onVisibleChanged: {  // 焦点切换
            if (visible) { card.sel = 0; card.forceActiveFocus() }
            else keyHandler.forceActiveFocus()
        }
    }
}
```

> **设计要点**：默认选中「取消」更安全；确认键支持 `Return/Enter/Space/Select` 四种 keycode；选中态用粗边框 + 高对比色确保电视观看距离可辨识。

---

---

## 五、Qt 模板修改（关键步骤）

**问题**：Qt 6.11.0 内置的 Android 构建模板与我们的环境有三处冲突：

| 冲突 | 后果 |
|------|------|
| AGP 9.0.0 需 Gradle 9.x | 构建失败 |
| compileSdk 28 不支持 Java 17 | `Could not compile Java 9+ source` |
| `androidx.core:1.17.0` 需 compileSdk 36 | AAR metadata check 失败 |

**解决**：修改 `~/Qt/6.11.0/android_armv7/src/android/templates/build.gradle`：

```groovy
buildscript {
    repositories { google(); mavenCentral() }
    dependencies {
        classpath 'com.android.tools.build:gradle:8.1.0'  // 降级到 8.1
        // 删除 kotlin 依赖行
    }
}
dependencies {
    implementation fileTree(dir: 'libs', include: ['*.jar', '*.aar'])
    implementation 'androidx.core:core:1.9.0'   // 降级到兼容 compileSdk 33 的版本
}
android {
    compileSdkVersion 33   // 硬编码为 33，覆盖 Qt 默认的 28
    // ...其余保持不变
}
```

> ⚠️ Qt 的 `androiddeployqt` 每次构建都用此模板重新生成 `android-build/build.gradle`。改模板是唯一持久方案，项目内的自定义 `android/build.gradle` 会被忽略。

---

## 六、踩坑全记录

### 坑1：NDK 版本不匹配 → 闪退

**现象**：APK 安装成功，启动即闪退，logcat 报错：
```
UnsatisfiedLinkError: cannot locate symbol "monotonic_buffer_resource"
referenced by "libQt6Core_armeabi-v7a.so"
```

**根因**：`monotonic_buffer_resource` 是 C++17 `<memory_resource>` 的符号，只在 NDK r26+ 的 libc++ 中提供。Qt 6.11.0 用 r27c 编译，如果构建时用了 NDK 25.2，打包的 libc++_shared.so 缺少该符号。

**排查方法**：
```bash
# 确认 Qt 编译时用的 NDK 版本
grep -r "android-ndk" ~/Qt/6.11.0/android_armv7/lib/cmake/Qt6Core/

# 确认当前构建的 NDK
echo $ANDROID_NDK_ROOT
# 如果是 25.2 → 错误！
```

**解决**：
```bash
export ANDROID_NDK_ROOT=~/Android/Sdk/ndk/android-ndk-r27c
rm -rf build/  # 必须清理 CMake 缓存
mkdir build && cd build
~/Qt/6.11.0/android_armv7/bin/qt-cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel 4
```

### 坑2：Gradle 下载超时

**现象**：编译卡在 `cmake --build .` 阶段很久，最终超时。

**根因**：Gradle 不走系统代理，尝试直连 `dl.google.com` 下载依赖失败。

**排查**：
```bash
# 检查 Gradle 代理配置
cat ~/.gradle/gradle.properties
# 如果没有或代理不对→ 需要配置
```

**解决**：见 2.2 节。

---

### 坑3：白屏 — QML 根元素用错

**现象**：应用显示纯白/纯黑屏幕，无任何内容。

**排查过程**：
1. 先用纯红色 Rectangle 测试 → 能渲染 ✓（说明 Qt 渲染管线正常）
2. 用 Window 代替 Rectangle → 仍然白屏？
3. 去掉 `import QtQuick.Controls` → QML 加载失败（`No root objects`）

**根因**：`Window` 需要 `import QtQuick.Controls` 模块才能正常创建。去掉 Controls 导入后 QML 解析器静默失败，不报具体错误，只返回空 root objects。

**另一个坑**：`adb screencap` 截图永远截不到 Qt Window 的内容（Linux framebuffer 限制）。截图文件大小正常但画面全黑/全白。验证 UI 必须用手机拍照。

### 坑4：返回键直接退出 ⭐

这是耗时最长、过程最曲折的一个坑。完整排查过程：

| 步骤 | 尝试 | 结果 | 控制台输出 |
|------|------|------|-----------|
| 1 | `Keys.onBackPressed` 挂在 `Window` 上 | 按键无反应，应用直接退出 | `Could not attach Keys property to: QQuickWindowQmlImpl is not an Item` |
| 2 | 改为挂在子 `Item` 上 | 仍直接退出 | `Process died: cch CRE` — Android 的 `onBackPressed()` 调了 `finish()` |
| 3 | 创建自定义 Activity，覆盖 `onBackPressed()` 为空 | 弹窗出来了！但卡住 | 焦点冲突，Button 无法操作 |
| 4 | 同时覆盖 `onKeyDown(KEYCODE_BACK)` 返回 true | App 完全不退出了 | 但也收不到 Qt 的 key 事件，QML 的 handler 不触发 |
| 5 | 只覆盖 `onBackPressed()`，`onKeyDown` 不管 | 能收到 QML 事件了 | 但 Dialog 的 Button 按不动 |
| 6 | 去掉 `focus: true`，用 `forceActiveFocus()` | 按钮能点了 | 但左/右键导航无效，焦点在按钮间跳不过去 |
| 7 | 改用纯 Rectangle 手写按钮 + `Keys.onPressed` 手动导航 | ✅ 完美 | 全部功能正常 |

**最终方案总结**：

```
返回键处理链路：
遥控器按返回
  → Android InputDispatcher
    → QtActivity.dispatchKeyEvent()
      → Qt C++ 引擎
        → QML Item.Keys.onBackPressed  ← 我们在这里处理！
          → toggle 弹窗显示/隐藏
  → (如果 QML 没处理) Android.onBackPressed()
    → 我们覆盖为空，阻止 finish()  ← 安全网
```

### 坑5：Qt Controls Button 在电视遥控器下不响应

**现象**：`Button { focus: true; KeyNavigation.right: btn2; onClicked: ... }` 在电视上完全无法用遥控器操作。

**根因分析**：
- Qt Quick Controls 2 的 `AbstractButton` 焦点系统设计时主要考虑触屏和鼠标
- 电视遥控器的 DPAD 事件 (`Qt.Key_Left/Right/Up/Down`) 被父级 `Item` 拦截，没有正确转发给 Button
- `KeyNavigation` 在嵌套较深时失效

**✅ 替代方案**：完全手写按钮逻辑
- 用 `Rectangle` + `Text` 模拟按钮外观
- 用 `Keys.onPressed` 监听方向键，手动维护 `selectedIndex`
- 用 `Qt.Key_Return/Enter/Space/Select` 四种 keycode 触发点击（兼容各种遥控器）
- 选中态用高对比度颜色 + 粗边框（蓝底黄边 vs 灰底），确保 3 米外看得清

### 坑6：退出卡顿

**现象**：点「确定」退出后，屏幕卡住 2-5 秒才返回主界面。

**根因**：`Qt.quit()` → `QCoreApplication::quit()` 会逐一卸载所有 Qt 插件、QML 引擎、OpenGL 上下文，在 Android 上耗时数秒。

**解决**：绕过 Qt 的清理流程，直接用 JNI 调 Android 原生 `Activity.finish()` + `_exit(0)`（见 3.4 节 main.cpp 中的 FastQuit 类）。

### 坑7：两个应用图标

**现象**：电视桌面出现两个一样的应用。

**根因**：修改 Manifest 包名后，旧包名 `org.qtproject.example.XunJianTV` 的应用没卸载，新包名 `com.cedar.xunjiantv` 又装了一个。

**解决**：
```bash
adb uninstall org.qtproject.example.XunJianTV
adb uninstall com.cedar.xunjiantv
# 然后重新安装
```

### 坑8：QML 缺少闭合括号 → 静默失败

**现象**：QML 加载报告 `No root objects after loading QML!`，但没有任何语法错误提示。

**根因**：修改 QML 时漏了 Window 的闭合 `}`，QML 解析器直接返回空对象树。

**排查技巧**：
```bash
python3 -c "
with open('main.qml') as f: c=f.read()
d=c.count('{')-c.count('}')
print('OK' if d==0 else f'Missing {d} braces')
"
```

更好的做法是在 C++ 中连接 `QQmlEngine::warnings` 信号获取详细错误（见 3.4 节）。

---

## 七、调试技巧大全

### 7.1 C++ 端日志（Release 版也能用！）

`qDebug()` 在 Release 模式被 `-DQT_NO_DEBUG` 彻底移除。必须用 Android NDK 原生日志：

```cpp
#include <android/log.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MyApp", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MyApp", __VA_ARGS__)
// 查看：adb logcat -s MyApp:*
```

### 7.2 QML 端日志

```qml
console.warn("Back pressed!")   // → logcat qml 标签
// 查看：adb logcat -s qml:*
```

### 7.3 定位「QML 加载成功但无画面」

**三板斧**：
1. 先用纯红色 Rectangle 做根元素测试 → 能渲染说明 Qt 管线正常
2. 检查是否漏了 `import QtQuick.Controls`（去掉后 Window 静默失败）
3. 在 C++ 中挂 `QQmlEngine::warnings` 信号——它会给出具体的 QML 错误行号

### 7.4 定位「按键无响应」

```bash
# 1. 先用 adb 模拟按键，排除遥控器硬件问题
adb shell input keyevent 4   # 返回键

# 2. 查看 logcat 确认 Qt 是否收到了事件
adb logcat -s XunJianTV:* qml:*

# 3. 如果日志无输出 → 可能 Java 层拦截了
#    如果日志有输出但弹窗不出现 → QML 焦点问题
#    如果弹窗出现但按钮不响应 → 焦点问题（见坑5）
```

### 7.5 定位「闪退」

```bash
# 抓崩溃日志
adb logcat -d | grep -E "FATAL|AndroidRuntime|SIGSEGV"
# 常见闪退原因：
# 1. NDK 版本不匹配 → 看 NDK 符号错误
# 2. QML 语法错误 → 连接 QQmlEngine::warnings
# 3. 资源文件缺失 → 检查 unzip -l APK | grep 文件名
```

### 7.6 APK 诊断命令

```bash
# 包名+Activity 是否正确
aapt2 dump xmltree --file AndroidManifest.xml app.apk | grep -A5 activity

# 架构是否正确（应该是 armeabi-v7a 不是 arm64-v8a）
unzip -l app.apk | grep "lib/arm"

# 自定义 Java 类是否编译进 dex
dexdump -f app.apk | grep -i "YourActivity"

# 查看 APK 里的全部文件列表
unzip -l app.apk | head -30
```

### 7.7 电视信息查看

```bash
adb shell getprop | grep -E 'product|model|build|sdk|abi'  # 硬件信息
adb shell wm size      # 屏幕分辨率
adb shell df -h /data  # 存储空间
adb shell cat /proc/meminfo | head -5  # 内存
```

### 7.8 QML 语法快速检查

```bash
python3 -c "
with open('main.qml') as f: c=f.read()
d=c.count('{')-c.count('}')
print('OK' if d==0 else f'Missing {d} braces')
"
```

---

## 八、一条龙脚本（精简版）

```bash
#!/bin/bash
export ANDROID_NDK_ROOT=~/Android/Sdk/ndk/android-ndk-r27c
PROJ=~/tvtest
DEV=<TV_IP>:5555

cd $PROJ && rm -rf build && mkdir build && cd build
~/Qt/6.11.0/android_armv7/bin/qt-cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel 4
~/Android/Sdk/build-tools/37.0.0/apksigner sign \
  --ks $PROJ/debug.keystore --ks-pass pass:android \
  --out $PROJ/XunJianTV.apk \
  build/android-build/build/outputs/apk/release/android-build-release-unsigned.apk
adb -s $DEV install -r $PROJ/XunJianTV.apk
adb -s $DEV shell am start -n com.xxx/.XxxActivity
```

---

## 九、心得总结

1. **NDK 版本必须对齐 Qt 编译时版本** — C++ ABI 兼容性是交叉编译的第一道门槛
2. **TV 不用标准 UI 组件** — Qt Controls 的 Button/Dialog 在遥控器下问题多，手写更可靠
3. **返回键需要 Java + QML 两层拦截** — Android 侧的 finish() 和 QML 的 Keys 缺一不可
4. **Keys 不能挂 Window 上** — 无声无息的坑，日志里只有一行 warning
5. **Qt.quit() 在 Android 上很慢** — JNI 调 finish() 秒退
6. **Qt 模板需要手动修改** — 否则 compileSdk/Gradle/AGP 三连不兼容
7. **adb screencap 截不到 Qt 画面** — 验证 UI 请拍照
8. **Gradle 代理配置占调试时间 30%** — 提前搞定
9. **arm64-v8a 的库在 32 位 TV 上直接废** — 确认 ABI 是第一步
10. **QML 缺少括号静默失败** — 加 QQmlEngine::warnings 信号捕获错误

---

*发表于 2026-06-10 · 分类 Qt / Android TV / 嵌入式开发*

