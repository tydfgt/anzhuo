# 电视 (Android TV) 编程 — AI 协作经验总结

> **目标设备**：小米电视 EA65 (及同类 Android TV)
> **开发框架**：Qt 6.11.0 + QML + CMake
> **最后更新**：2026-06-10

---

## 一、目标电视硬件/软件速查

| 项目 | 详情 |
|------|------|
| 设备型号 | 小米电视 EA65 (MiTV-ASTP0, codename: mulan) |
| 操作系统 | Android 9 (API 28) |
| CPU | Amlogic Cortex-A35 × 4 (ARMv7) |
| GPU | Mali-G31 |
| 内存 | 1.5 GB RAM |
| 存储 | 4.5 GB /data 可用 |
| CPU 架构 | **armeabi-v7a (32-bit only)** — 不支持 arm64-v8a！ |
| 屏幕 | 1920×1080, 横屏 |
| 触屏 | 无（纯遥控器操作） |
| ADB | WiFi 连接, 默认端口 5555 |

> **关键约束**：APK 只能编译 **armeabi-v7a** 单架构，不能编译 arm64-v8a。

---

## 二、开发机环境

| 工具 | 版本 | 路径 | 说明 |
|------|------|------|------|
| Qt | 6.11.0 | `~/Qt/6.11.0/` | 预编译了 android_armv7 |
| NDK | **r27c** (必须) | `~/Android/Sdk/ndk/android-ndk-r27c` | Qt 6.11.0 用此版本编译 |
| SDK Platform | android-28 | `~/Android/Sdk/platforms/android-28/` | 对齐电视 API 28 |
| Build Tools | 37.0.0 | `~/Android/Sdk/build-tools/37.0.0/` | apksigner |
| JDK | OpenJDK 17 | `/usr/lib/jvm/java-17-openjdk-amd64` | |
| CMake | 3.22.1+ | 系统默认 | |
| ADB | 37.0.0 | `~/Android/Sdk/platform-tools/adb` | |
| 签名密钥 | debug.keystore | 项目根目录 | alias=debug, pass=android |

### 2.1 确认 NDK 版本正确（极其重要）

```bash
# Qt 6.11.0 编译时用的 NDK 版本
ls ~/Qt/6.11.0/android_armv7/lib/cmake/Qt6Core/Qt6CoreTargets.cmake  # 查看 NDK 路径引用

# 构建前必须设置：
export ANDROID_NDK_ROOT=/home/cedar/Android/Sdk/ndk/android-ndk-r27c
```

---

## 三、❌ 常见致命错误与解决方案

### 3.1 NDK 版本不匹配 → 闪退

| 现象 | 根因 | 解决 |
|------|------|------|
| App 启动即闪退 | NDK 25.2 被错误使用 | `export ANDROID_NDK_ROOT=.../android-ndk-r27c` |
| `UnsatisfiedLinkError: monotonic_buffer_resource` | Qt 6.11.0 用 r27c 编译，r27c 的 libc++_shared.so 才有 `<memory_resource>` | 强制指定 r27c，然后 **clean 重建** |
| 即使改了环境变量仍闪退 | CMake 缓存了旧 NDK 路径 | 删除 `build/` 目录，重新 `qt-cmake` |

```bash
# 完整清理重建：
rm -rf build/
mkdir build && cd build
export ANDROID_NDK_ROOT=/home/cedar/Android/Sdk/ndk/android-ndk-r27c
~/Qt/6.11.0/android_armv7/bin/qt-cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel 4
```

### 3.2 QML 根元素必须用 Window + import QtQuick.Controls

**现象**：QML 加载成功但屏幕空白。

**根因**：
- `Rectangle` 作根元素会渲染，但无法正常创建顶层窗口
- `Window` 作根元素时必须同时 `import QtQuick.Controls`，否则 QML 解析失败
- `adb screencap` 无法截取 Qt Window 表面（Linux framebuffer 问题），截图永远空白

**✅ 正确做法**：
```qml
import QtQuick
import QtQuick.Controls  // ← 必须！Window 依赖 Controls 模块

Window {
    visible: true
    width: 1920; height: 1080
    color: "#FFFFFF"
}
```

> ⚠️ 去掉 Controls import 后 QML 报 `No root objects after loading QML!`，但无具体错误信息。通过 `QQmlEngine::warnings` 信号才能看到详细 QML 错误。

### 3.3 Android TV 返回键 — 完整排坑流程

**现象**：按遥控器「返回」键应用直接退出（无确认框）。

**排查步骤与发现**：

| 步骤 | 尝试 | 结果 | 发现 |
|------|------|------|------|
| 1 | `Keys.onBackPressed` 挂在 `Window` 上 | 不生效 | 日志：`Could not attach Keys property to: QQuickWindowQmlImpl is not an Item` |
| 2 | 改为挂在 `Item` 上 | 仍不生效 | 应用仍然直接退出 |
| 3 | 加 `adb logcat` 查看 | Process died | Android 的 `onBackPressed()` 调了 `finish()` |
| 4 | 创建自定义 Activity 覆盖 `onBackPressed()` | 弹窗弹出！但卡住 | 焦点冲突，无法操作按钮 |
| 5 | 去掉 `focus: true`，用 `forceActiveFocus()` | 按钮能点了 | 左/右键导航仍无效 |
| 6 | 改用纯 Rectangle 手写按钮 + 手动 Keys.onPressed | 全部正常 | Qt Controls Button 在 TV 遥控器下焦点导航不可靠 |

**最终方案（三处修改）**：

**① Java 自定义 Activity**（`android/src/.../XunJianTvActivity.java`）：
```java
public class XunJianTvActivity extends QtActivity {
    @Override
    public void onBackPressed() {
        // 空实现，阻止 super.onBackPressed() → finish()
    }
}
```

**② QML 用 Item 接收按键**（非 Window）：
```qml
Window {
    Item {
        id: keyHandler
        anchors.fill: parent
        Keys.onBackPressed: (event) => {
            event.accepted = true
            exitOverlay.visible = !exitOverlay.visible
        }
    }
}
```

**③ TV 弹窗用纯 Rectangle + 手动焦点**（不用 Dialog/Button）：
```qml
Rectangle {
    id: dialogCard
    focus: true
    property int selectedIndex: 0
    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Left)  selectedIndex = 0
        if (event.key === Qt.Key_Right) selectedIndex = 1
        if (event.key === Qt.Key_Return) { /* 根据 selectedIndex 执行 */ }
    }
    // 按钮用 Rectangle 手绘，根据 selectedIndex 改变颜色/边框
}
```

### 3.4 Qt Quick Controls Button 在电视上不可靠

**现象**：`Button` 的 `focus: true` + `KeyNavigation` 在 Android TV 遥控器下导航失败，按钮无法获取焦点或方向键无响应。

**根因**：Qt Quick Controls 2 的 `AbstractButton` 焦点系统在 Android TV 的 DPAD 输入模式下不兼容。方向键事件可能被父级 Item 拦截。

**✅ 解决方案**：完全放弃 Controls 的 Button，手写 Rectangle + Text 模拟按钮，用 `Keys.onPressed` 手动处理导航和确认。

```qml
// ❌ TV 上不可靠
Button { id: btn; focus: true; KeyNavigation.right: btn2; onClicked: ... }

// ✅ TV 上可靠
Rectangle {
    property int selectedIndex: 0
    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Left)  selectedIndex = 0
        if (event.key === Qt.Key_Right) selectedIndex = 1
        if (event.key === Qt.Key_Return) { /* 执行 */ }
    }
    Row {
        Rectangle {  // 按钮1
            color: selectedIndex === 0 ? "blue" : "gray"
            border.width: selectedIndex === 0 ? 4 : 1
        }
        Rectangle {  // 按钮2
            color: selectedIndex === 1 ? "red" : "pink"
            border.width: selectedIndex === 1 ? 4 : 1
        }
    }
}
```

**关键细节**：
- 焦点必须在弹窗卡片上（`dialogCard.focus: true` + `forceActiveFocus()`）
- 左/右键实现用 `if (key === Qt.Key_Left)` 而非 toggle，避免焦点混乱
- 确认键除 `Qt.Key_Return` 外还要处理 `Qt.Key_Enter`、`Qt.Key_Space`、`Qt.Key_Select`
- 默认选中「取消」更安全（防止误退出）

### 3.5 Qt.quit() 退出慢→ 用 JNI 秒退

**现象**：点「确定」退出后卡顿 2-5 秒才退出。

**根因**：`Qt.quit()` 在 Android 上会完整卸载所有 Qt 插件和库，清理耗时。

**✅ 解决方案**：用 JNI 直接调 `Activity.finish()` + `_exit(0)`：

```cpp
// main.cpp
class FastQuit : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE void quit() {
        QJniObject activity = QJniObject::callStaticObjectMethod(
            "org/qtproject/qt/android/QtNative", "activity",
            "()Landroid/app/Activity;");
        if (activity.isValid())
            activity.callMethod<void>("finish");
        ::_exit(0);
    }
};

// 暴露给 QML
engine.rootContext()->setContextProperty("fastQuit", &fastQuit);
```

```qml
// QML 中
onClicked: fastQuit.quit()  // 代替 Qt.quit()
```

### 3.6 Qt Android 构建模板必须修改

**问题链**：Qt 6.11.0 内置的 Android 模板使用 AGP 9.0.0 + compileSdk 28，与我们的环境冲突：

| 冲突 | 后果 | 解决 |
|------|------|------|
| AGP 9.0.0 需要 Gradle 9.x | 构建失败 | 降级到 AGP 8.1.0 |
| compileSdk 28 不支持 Java 17 | `Could not compile Java 9+ source` | 升至 compileSdk 33 |
| `androidx.core:1.17.0` 需 compileSdk 36 | checkReleaseAarMetadata 失败 | 降级到 1.9.0 |
| `androidx.core:1.12.0` 需 compileSdk 34 | 同上 | 降级到 1.9.0 |
| `androidx.core:1.9.0` 兼容 compileSdk 33 | ✅ 通过 | 最终采用 |

**修改文件**：`~/Qt/6.11.0/android_armv7/src/android/templates/build.gradle`
```groovy
dependencies {
    classpath 'com.android.tools.build:gradle:8.1.0'  // 降级
}
// 删除 kotlin 依赖
implementation 'androidx.core:core:1.9.0'  // 降级
// compileSdkVersion 改为 33（硬编码）
compileSdkVersion 33
```

> ⚠️ Qt 的 `androiddeployqt` 每次构建都会用此模板生成 `android-build/build.gradle`，修改模板是唯一持久方案。自定义的 `android/build.gradle` 会被忽略。

### 3.4 Release 版 qDebug 无输出

| 现象 | 根因 | 解决 |
|------|------|------|
| `qDebug()` 输出不显示 | Release 编译 `-DQT_NO_DEBUG` 彻底移除 | 用 Android 原生日志 |

```cpp
// ✅ Android 调试日志（Release 也能输出）
#include <android/log.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "XunJianTV", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "XunJianTV", __VA_ARGS__)

// 查看：
adb -s 192.168.3.101:5555 logcat -s XunJianTV:*
```

### 3.5 CMake 中 qt_add_resources 顺序

```cmake
# ❌ 错误：qt_add_resources 在 qt_add_executable 之前
qt_add_resources(XunJianTV ...)  # 报错 "XunJianTV is not a target"

# ✅ 正确：先创建 target，再加资源
qt_add_executable(XunJianTV MANUAL_FINALIZATION main.cpp)
qt_add_resources(XunJianTV "qml_and_assets"
    PREFIX "/"
    FILES main.qml hengbanlogo.png
)
```

---

## 四、标准项目结构与模板

### 4.1 文件结构

```
tvtest/
├── CMakeLists.txt              # Qt6 CMake 项目配置
├── main.cpp                    # C++ 入口（含 Android 日志）
├── main.qml                    # QML 界面
├── hengbanlogo.png             # 资源图片
├── debug.keystore              # 签名密钥 (pass: android)
├── XunJianTV.apk               # 最终签名 APK
├── build/                      # CMake 构建输出
└── android/
    ├── AndroidManifest.xml     # 使用自定义 Activity
    ├── build.gradle            # Gradle 配置
    ├── res/                    # 图标/主题资源
    │   ├── drawable-mdpi/icon.png
    │   ├── drawable-hdpi/icon.png
    │   ├── drawable-xhdpi/icon.png
    │   ├── drawable-xxhdpi/icon.png
    │   ├── values/strings.xml
    │   └── values/themes.xml
    └── src/
        └── com/cedar/xunjiantv/
            └── XunJianTvActivity.java   # 自定义 Activity
```

### 4.2 CMakeLists.txt 模板

```cmake
cmake_minimum_required(VERSION 3.16)
project(YourApp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUICC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)

qt_add_executable(YourApp MANUAL_FINALIZATION main.cpp)

# 资源（必须在 qt_add_executable 之后）
qt_add_resources(YourApp "qml_and_assets"
    PREFIX "/"
    FILES main.qml logo.png
)

target_link_libraries(YourApp PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)

qt_finalize_executable(YourApp)

if(ANDROID)
    set_target_properties(YourApp PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 28
    )
endif()
```

### 4.3 AndroidManifest.xml 模板（TV 专用）

```xml
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="com.your.package"
    android:versionCode="1"
    android:versionName="1.0.0">

    <uses-permission android:name="android.permission.INTERNET" />

    <!-- TV 应用声明 -->
    <uses-feature android:name="android.software.leanback" android:required="true" />
    <uses-feature android:name="android.hardware.touchscreen" android:required="false" />

    <application
        android:label="你的应用名"
        android:theme="@style/Theme.YourApp"
        android:icon="@drawable/icon"
        android:banner="@drawable/icon">

        <activity
            android:name="com.your.package.YourTvActivity"    ← 自定义 Activity
            android:label="你的应用名"
            android:configChanges="orientation|uiMode|screenLayout|screenSize|smallestScreenSize|layoutDirection|locale|fontScale|keyboard|keyboardHidden|navigation"
            android:screenOrientation="landscape"
            android:launchMode="singleTop">

            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
                <category android:name="android.intent.category.LEANBACK_LAUNCHER" />
            </intent-filter>

            <meta-data android:name="android.app.lib_name" android:value="YourApp" />
        </activity>
    </application>
</manifest>
```

### 4.4 build.gradle 模板

```groovy
buildscript {
    repositories { google(); mavenCentral() }
    dependencies { classpath 'com.android.tools.build:gradle:8.1.0' }
}
repositories { google(); mavenCentral() }
apply plugin: 'com.android.application'

android {
    namespace 'com.your.package'
    compileSdk 33

    defaultConfig {
        applicationId 'com.your.package'
        minSdk 28
        targetSdk 28
        versionCode 1
        versionName '1.0.0'
        // 仅编译 armeabi-v7a（32 位 ARM — 小米电视架构）
        ndk {
            abiFilters 'armeabi-v7a'
        }
    }

    compileOptions {
        sourceCompatibility JavaVersion.VERSION_17
        targetCompatibility JavaVersion.VERSION_17
    }
}
```

---

## 五、完整构建→部署流水线

### 5.1 一键命令

```bash
# ======== 1. 清理并配置 ========
rm -rf /home/cedar/anzhuo/tvtest/build/
mkdir -p /home/cedar/anzhuo/tvtest/build && cd /home/cedar/anzhuo/tvtest/build

export ANDROID_NDK_ROOT=/home/cedar/Android/Sdk/ndk/android-ndk-r27c
~/Qt/6.11.0/android_armv7/bin/qt-cmake .. -DCMAKE_BUILD_TYPE=Release

# ======== 2. 编译 (约 13 秒) ========
cmake --build . --parallel 4

# ======== 3. 签名 ========
~/Android/Sdk/build-tools/37.0.0/apksigner sign \
  --ks /home/cedar/anzhuo/tvtest/debug.keystore \
  --ks-pass pass:android \
  --ks-key-alias debug \
  --key-pass pass:android \
  --out /home/cedar/anzhuo/tvtest/XunJianTV.apk \
  /home/cedar/anzhuo/tvtest/build/android-build/build/outputs/apk/release/android-build-release-unsigned.apk

# ======== 4. 安装到电视 ========
adb -s 192.168.3.101:5555 install -r /home/cedar/anzhuo/tvtest/XunJianTV.apk

# ======== 5. 启动应用 ========
adb -s 192.168.3.101:5555 shell am start \
  -n com.cedar.xunjiantv/com.cedar.xunjiantv.XunJianTvActivity
```

> **注意**：旧版本可能以 `org.qtproject.example.XunJianTV` 包名残留，需要卸载干净
> ```bash
> adb uninstall org.qtproject.example.XunJianTV
> adb uninstall com.cedar.xunjiantv
> ```

### 5.2 创建签名密钥（首次）

```bash
keytool -genkey -v -keystore debug.keystore \
  -alias debug -keyalg RSA -keysize 2048 -validity 10000 \
  -storepass android -keypass android \
  -dname "CN=Debug, OU=Dev, O=TV, L=GZ, ST=GD, C=CN"
```

---

## 六、电视 ADB 调试技巧

### 6.1 WiFi 连接

```bash
# 首次连接（需电视开启「开发者选项 → ADB调试」）
adb connect 192.168.3.101:5555

# 验证连接
adb -s 192.168.3.101:5555 shell getprop ro.product.model
# 输出: MiTV-ASTP0
```

### 6.2 常见断连原因与处理

| 原因 | 处理 |
|------|------|
| 插拔 U 盘/外设 | 电视 ADB 服务重启，需电视端重开 ADB 调试开关 |
| 电视息屏/待机 | 网络可能断开，唤醒后重新 `adb connect` |
| WiFi 切换 | 重新连接 |

### 6.3 实用 ADB 命令

```bash
# 查看电视完整信息
adb -s 192.168.3.101:5555 shell getprop | grep -E 'product|model|build|sdk|abi'

# 查看 CPU 架构
adb -s 192.168.3.101:5555 shell getprop ro.product.cpu.abi
# 输出: armeabi-v7a

# 查看日志
adb -s 192.168.3.101:5555 logcat -s XunJianTV:* Qt:*

# 截屏（注意：可能捕获不到 Qt Window 表面！）
adb -s 192.168.3.101:5555 exec-out screencap -p > screen.png

# 卸载应用
adb -s 192.168.3.101:5555 uninstall org.qtproject.example.XunJianTV

# 强制停止
adb -s 192.168.3.101:5555 shell am force-stop org.qtproject.example.XunJianTV
```

---

## 七、QML 在 Android TV 上的实战经验

### 7.1 焦点管理（核心！）

TV 没有触屏，遥控器发出 DPAD 事件 (`Qt.Key_Left/Right/Up/Down/Return`)。

**❌** `Button` 的 `focus: true` + `KeyNavigation` — 在 TV 上不可靠
**✅** 纯 Rectangle 手写按钮 + `Keys.onPressed` 手动处理

```qml
Rectangle {
    id: card
    focus: true  // 必须显式声明
    property int idx: 0
    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Left)   idx = 0  // 左移到按钮0
        if (event.key === Qt.Key_Right)  idx = 1  // 右移到按钮1
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
            || event.key === Qt.Key_Space || event.key === Qt.Key_Select) {
            // 确认操作
        }
    }
}
```

### 7.2 弹窗实现

**❌** `Dialog { modal: true; Button { ... } }` — Button 焦点有问题
**✅** `Rectangle` 遮罩 + 卡片 + 手写按钮

选中态用高对比度颜色 + 粗边框：
```qml
// 未选中：灰底细框    选中：蓝底粗框（黄色边框更醒目）
color: idx === 0 ? "#e3f2fd" : "#f5f5f5"
border.width: idx === 0 ? 4 : 1
```

### 7.3 字体与尺寸

TV 观看距离远（3米+）：
- 正文：≥ 28px
- 标题：≥ 52px + `font.weight: Font.Bold`
- 按钮文字：≥ 28px

### 7.4 禁止触屏手势

- ❌ PinchArea / SwipeView / Flickable
- ✅ 方向键 + 确认键

### 7.5 颜色选择

- 选中态：需极高对比度（如选中=深蓝底+黄边框，未选中=浅灰底）
- 确认按钮：红色系（用户习惯认知）
- 背景：推荐稍微柔和的白色 `#F5F5F5` 而非纯 `#FFFFFF`（TV 背光强）

---

## 八、调试技巧汇总

### 8.1 C++ 侧日志（Release 版也能用）

```cpp
#include <android/log.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "XunJianTV", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "XunJianTV", __VA_ARGS__)
```

### 8.2 QML 侧日志

```qml
// console.warn 输出到 logcat 的 qml 标签
console.warn("Back pressed! dialog.opened=" + exitDialog.opened)
// 查看：adb logcat -s qml:*
```

### 8.3 捕获 QML 加载错误

```cpp
QObject::connect(&engine, &QQmlEngine::warnings, &app,
    [](const QList<QQmlError> &w) {
        for (const auto &e : w)
            LOGE("QML ERROR: %s", qPrintable(e.toString()));
    });
```

### 8.4 QML 语法快速检查

```bash
python3 -c "
with open('main.qml') as f: c=f.read()
d=c.count('{')-c.count('}')
print('OK' if d==0 else f'Missing {d} braces')
"
```

### 8.5 模拟遥控器操作

```bash
# 返回键
adb shell input keyevent 4
# 方向键：19=上 20=下 21=左 22=右 23=确认
adb shell input keyevent 22  # 右
adb shell input keyevent 23  # 确认
```

### 8.6 APK 内容检查

```bash
# 查看包名和 Activity
~/Android/Sdk/build-tools/37.0.0/aapt2 dump xmltree --file AndroidManifest.xml XunJianTV.apk | grep -A5 activity

# 查看 .so 架构
unzip -l XunJianTV.apk | grep "\.so" | head -5

# 查看 Java 类
~/Android/Sdk/build-tools/37.0.0/dexdump -f XunJianTV.apk | grep -i yourclass
```

### 8.7 Gradle 网络问题

```bash
# 设置代理
cat > ~/.gradle/gradle.properties << 'EOF'
systemProp.http.proxyHost=127.0.0.1
systemProp.http.proxyPort=7890
systemProp.https.proxyHost=127.0.0.1
systemProp.https.proxyPort=7890
EOF
```

---

## 九、给 AI 的提示词模板

```
我要在小米电视 EA65 (Android 9, armeabi-v7a 32位) 上用 Qt 6.11.0 + QML + CMake 开发。
NDK 用 r27c，路径 ~/Android/Sdk/ndk/android-ndk-r27c。
电视没有触屏，只有遥控器（方向键+确认+返回）。
返回键需要自定义 Android Activity 覆盖 onBackPressed()。
不用 adb screencap 截图——截不到 Qt 窗口，用手机拍照验证。
调试用 __android_log_print 打日志，adb logcat -s 查看。
先 clean 再 build。
```

---

## 十、已知问题与限制

| 问题 | 影响 | 方案 |
|------|------|------|
| `adb screencap` 截不到 Qt Window | 无法远程截图 | 手机拍照 |
| Qt Controls Button 焦点在 TV 上不可靠 | 无法导航 | 手写 Rectangle + Keys.onPressed |
| `Qt.quit()` 退出慢 | 卡 2-5 秒 | JNI `finish()` + `_exit(0)` |
| Qt 模板 AGP 9.0 需 Gradle 9.x | 构建失败 | 修改 Qt 模板用 AGP 8.1 |
| compileSdk 28 不支持 Java 17 编译 | 构建失败 | 模板设 compileSdk 33 |
| 旧包名 `org.qtproject.example.XunJianTV` 残留 | 两个应用图标 | `adb uninstall` 清理 |
| TV 内存仅 1.5GB | 大图片/视频 OOM | 压缩资源 |
| 仅 32 位 ARM | 不能装 arm64 库 | 全部依赖需 armeabi-v7a 版本 |

---

## 十一、快速排查清单

1. ☐ **NDK r27c**：`echo $ANDROID_NDK_ROOT`
2. ☐ **Clean 重建**：`rm -rf build/ && qt-cmake ..`
3. ☐ **Qt 模板已修改**：`grep compileSdk ~/Qt/6.11.0/android_armv7/src/android/templates/build.gradle`
4. ☐ **Gradle 代理**：`cat ~/.gradle/gradle.properties`
5. ☐ **android-33 平台已装**：`ls ~/Android/Sdk/platforms/`
6. ☐ **APK 含 armeabi-v7a**：`unzip -l XunJianTV.apk | grep .so`
7. ☐ **日志**：`adb logcat -s XunJianTV:*`
8. ☐ **QML 括号平衡**：Python 快速检查
9. ☐ **自定义 Activity 在 dex**：`dexdump -f XunJianTV.apk | grep XunJian`
10. ☐ **旧包已卸载**：`adb shell pm list packages | grep xunjiantv`
11. ☐ **验证用手机拍照**：不要用 adb screencap
