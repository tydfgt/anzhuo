# Android 模拟器安装与 VSCode 配置教程

> 系统环境：Ubuntu，FlClash 代理运行在 127.0.0.1:7890

## 一、前提条件

确保以下目录已存在：

- Android SDK：`/home/cedar/Android/Sdk`
- Qt for Android：`/home/cedar/Qt/6.11.0/android_arm64_v8a`

如果 `~/.android/repositories.cfg` 不存在，先创建：

```bash
mkdir -p ~/.android
touch ~/.android/repositories.cfg
```

## 二、安装系统镜像

使用 FlClash 代理安装（国内网络无法直接访问 Google 服务器）：

```bash
echo "y" | /home/cedar/Android/Sdk/cmdline-tools/latest/bin/sdkmanager \
  --proxy=http \
  --proxy_host=127.0.0.1 \
  --proxy_port=7890 \
  --no_https \
  "system-images;android-34;default;x86_64"
```

- `--proxy=http` 指定代理类型
- `--proxy_host` 和 `--proxy_port` 指向本机 FlClash 代理
- `--no_https` 使用 HTTP 协议通过代理下载
- 安装过程中提示接受协议，输入 `y` 回车

> 国内镜像源（阿里云、腾讯云等）对 sdkmanager 的支持不稳定，建议直接用代理。
> 如果 FlClash 端口不是 7890，可在 FlClash 设置中查看。

## 三、创建模拟器（AVD）

```bash
/home/cedar/Android/Sdk/cmdline-tools/latest/bin/avdmanager create avd \
  -n qt_demo \
  -k "system-images;android-34;default;x86_64" \
  -d "pixel_6"
```

提示 `Do you wish to create a custom hardware profile? [no]` 时直接回车（使用默认配置）。

## 四、启动模拟器

```bash
/home/cedar/Android/Sdk/emulator/emulator -avd qt_demo &
```

启动成功后会弹出模拟器窗口，等待模拟器完全启动（看到主屏幕）。

## 五、安装 APK 到模拟器

```bash
# 确认模拟器已连接
adb devices

# 安装 APK
adb install /home/cedar/anzhuo/canzhuo/android-build/build/outputs/apk/debug/android-build-debug.apk
```

安装成功后在模拟器应用列表中找到"Qt演示程序"点击运行。

## 六、在 VSCode 中配置

### 1. 安装 VSCode 扩展

在扩展商店搜索安装 **Android**（作者 adelphes），提供模拟器管理和 ADB 功能。

### 2. 配置 settings.json

按 `Ctrl+,` 打开设置，点击右上角"打开 settings.json"，添加：

```json
{
    "android.sdkPath": "/home/cedar/Android/Sdk",
    "android.emulatorPath": "/home/cedar/Android/Sdk/emulator/emulator",
    "android.adbPath": "/home/cedar/Android/Sdk/platform-tools/adb"
}
```

### 3. 快捷操作

按 `Ctrl+Shift+P` 输入：

- `Android: Start Emulator` — 选择并启动模拟器
- `Android: Install APK` — 安装 APK 到模拟器
- `Android: Logcat` — 实时查看日志

## 七、构建配置切换（x86_64 ↔ ARM64）

### 切换为 x86_64（在模拟器上运行）

```bash
cd ~/anzhuo/canzhuo
make clean
ANDROID_NDK_ROOT=~/Android/Sdk/ndk/android-ndk-r27c \
  ~/Qt/6.11.0/gcc_64/bin/qmake6 -o Makefile QtDemo.pro \
  -qtconf ~/Qt/6.11.0/android_x86_64/bin/target_qt.conf \
  -spec android-clang
make -j$(nproc)
cp libQtDemo_x86_64.so android-build/libs/x86_64/
cp ~/Android/Sdk/ndk/android-ndk-r27c/.../x86_64-linux-android/libc++_shared.so android-build/libs/x86_64/
# 修改 gradle.properties: qtTargetAbiList=x86_64, qtAndroidDir=android_x86_64
~/Qt/6.11.0/gcc_64/bin/androiddeployqt --input android-QtDemo-deployment-settings.json --output android-build --android-platform android-36 --gradle
adb install android-build/build/outputs/apk/debug/android-build-debug.apk
```

### 切换为 ARM64（真机安装）

```bash
make clean
ANDROID_NDK_ROOT=~/Android/Sdk/ndk/android-ndk-r27c \
  ~/Qt/6.11.0/gcc_64/bin/qmake6 -o Makefile QtDemo.pro \
  -qtconf ~/Qt/6.11.0/android_arm64_v8a/bin/target_qt.conf \
  -spec android-clang
make -j$(nproc)
cp libQtDemo_arm64-v8a.so android-build/libs/arm64-v8a/
cp ~/Android/Sdk/ndk/android-ndk-r27c/.../aarch64-linux-android/libc++_shared.so android-build/libs/arm64-v8a/
# 修改 gradle.properties: qtTargetAbiList=arm64-v8a, qtAndroidDir=android_arm64_v8a
~/Qt/6.11.0/gcc_64/bin/androiddeployqt --input android-QtDemo-deployment-settings.json --output android-build --android-platform android-36 --gradle
adb install android-build/build/outputs/apk/debug/android-build-debug.apk
```

## 八、常见问题

### 1. NDK 版本不匹配导致闪退

**现象**：`UnsatisfiedLinkError: cannot locate symbol "_ZTVNSt6__ndk13pmr25monotonic_buffer_resourceE"`

**原因**：Qt 6.11.0 需要 **NDK r27c**，系统自带的 NDK 25 版本过低，libc++ 符号不兼容。

**解决**：
```bash
# 下载 NDK r27c
# https://dl.google.com/android/repository/android-ndk-r27c-linux.zip
unzip android-ndk-r27c-linux.zip -d ~/Android/Sdk/ndk/
# 构建时指定 NDK 路径
ANDROID_NDK_ROOT=~/Android/Sdk/ndk/android-ndk-r27c
# gradle.properties 中也要更新
androidNdkVersion=27.2.12479018
```

### 2. Redmi + Android 15 无障碍死锁闪退

**现象**：
```
Failed to acquire deadlock protector for 'QAndroidPlatformOpenGLWindow::eglSurface()'
while already locked by 'QtAndroidAccessibility::runInObjectContext()'
```

**原因**：Qt 6.11.0 新增的死锁保护器与 MIUI 无障碍服务（`MLAaccessibilityService`）冲突。

**临时验证**：
```bash
# 关闭无障碍测试（确认问题用，测试完后记得恢复）
adb shell settings put secure accessibility_enabled 0
adb shell settings put secure enabled_accessibility_services ""
# 恢复
adb shell settings put secure accessibility_enabled 1
adb shell settings put secure enabled_accessibility_services "com.milink.service/com.miui.circulate.world.MLAccessibilityService"
```

**终极方案**：降级到 Qt 6.8 LTS（该版本无死锁保护器 bug）。

### 3. ARM64 模拟器无法在 x86_64 上运行

QEMU2 不支持跨架构模拟。x86_64 电脑只能运行 x86_64 模拟器。

- **日常开发**：用 x86_64 模拟器
- **真机测试**：USB 连手机装 ARM64 APK

### 4. KVM 加速


模拟器需要 KVM 才能流畅运行：

```bash
# 检查 KVM 是否可用
kvm-ok

# 安装 KVM
sudo apt install qemu-kvm libvirt-daemon-system libvirt-clients bridge-utils
sudo adduser cedar kvm
# 安装后需重新登录
```

### 2. 闪退排查

如果 APP 安装后闪退：

```bash
# 清除旧日志
adb logcat -c

# 启动 APP，然后查看日志
adb logcat | grep -iE "(FATAL|AndroidRuntime|QtDemo|qtproject|SIGSEGV)"
```

把日志贴给我，我帮你分析原因。

### 3. 代理不可用

如果 FlClash 没有运行或端口变了：

```bash
# 查看 FlClash 是否在运行
ps aux | grep FlClash | grep -v grep

# 查看代理端口
ss -tlnp | grep FlClash
```
