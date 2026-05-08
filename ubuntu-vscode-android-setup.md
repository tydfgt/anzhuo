# Ubuntu 22.04 + VS Code 安卓开发环境搭建

## 当前已具备

| 项目 | 状态 |
|------|------|
| Ubuntu 22.04 | ✅ |
| OpenJDK 17 | ✅ |
| VS Code | ✅ |
| Android SDK | ❌ 需要安装 |

---

## 第一步：安装 Android SDK 命令行工具

系统自带的 apt 包版本太旧，建议使用官方最新版。

```bash
# 创建 SDK 目录
mkdir -p ~/Android/Sdk

# 下载最新的命令行工具
# 官方地址（需科学上网）：
#   https://dl.google.com/android/repository/commandlinetools-linux-13114758_latest.zip
# 国内用户可从下面镜像任选一个（两个是同一个文件）：
#   腾讯云：https://mirrors.cloud.tencent.com/AndroidSDK/commandlinetools-linux-13114758_latest.zip
#   北外：  https://mirrors.bfsu.edu.cn/AndroidSDK/commandlinetools-linux-13114758_latest.zip

cd /tmp
wget https://mirrors.cloud.tencent.com/AndroidSDK/commandlinetools-linux-13114758_latest.zip

# 解压到 SDK 目录
mkdir -p ~/Android/Sdk/cmdline-tools
unzip commandlinetools-linux-13114758_latest.zip -d ~/Android/Sdk/cmdline-tools

# 重命名为 latest（sdkmanager 要求此目录名）
mv ~/Android/Sdk/cmdline-tools/cmdline-tools ~/Android/Sdk/cmdline-tools/latest

rm commandlinetools-linux-13114758_latest.zip
```

---

## 第二步：配置环境变量

编辑 `~/.bashrc`（如果用 zsh 则编辑 `~/.zshrc`），在末尾添加：

```bash
export ANDROID_HOME=$HOME/Android/Sdk
export ANDROID_SDK_ROOT=$HOME/Android/Sdk
export PATH=$ANDROID_HOME/cmdline-tools/latest/bin:$PATH
export PATH=$ANDROID_HOME/platform-tools:$PATH
export PATH=$ANDROID_HOME/emulator:$PATH
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64
```

然后生效：

```bash
source ~/.bashrc
```

---

## 第三步：安装 SDK 组件

```bash
# 查看可用的 SDK 组件
sdkmanager --list

# 安装必要的组件（以 API 36 为例，可根据需要调整）
sdkmanager "platform-tools" \
           "platforms;android-36" \
           "build-tools;36.0.0" \
           "emulator" \
           "system-images;android-36;google_apis_playstore;x86_64"

# 接受许可证（会逐个弹出确认，全部选 y）
sdkmanager --licenses
```

> **API 版本选择建议**：2026 年建议至少用 `android-36`，用 `sdkmanager --list | grep platforms` 查看最新可用版本。

---

## 第四步：中国大陆网络加速方案

`sdkmanager` 和 Gradle 默认从 Google 服务器下载，在国内可能速度很慢或无法连接。下面提供几种加速方案。

### 方案一：HTTP 代理

如果你有代理工具，可以让 sdkmanager 走代理：

```bash
# 使用代理（以 clash 默认端口为例）
# ⚠️ 注意：--proxy 必须直接跟在 sdkmanager 命令后面，不要用 SDKMANAGER_OPTS 环境变量！
# 因为 SDKMANAGER_OPTS 会被当作 JVM 参数传给 Java，导致 JVM 报错：
#   Unrecognized option: --proxy=http
#   Error: Could not create the Java Virtual Machine.
sdkmanager --proxy=http --proxy_host=127.0.0.1 --proxy_port=7890 "platform-tools"
```

### 方案二：使用国内镜像手动下载

如果不想配置代理，可以直接从国内镜像站下载 SDK 组件包，手动解压到对应目录。下面以腾讯云镜像为例：

```bash
# 先设置镜像地址变量
MIRROR=https://mirrors.cloud.tencent.com/AndroidSDK

# 下载 platform-tools
wget $MIRROR/platform-tools-latest-linux.zip
unzip platform-tools-latest-linux.zip -d $ANDROID_HOME/
rm platform-tools-latest-linux.zip

# 下载 Android 平台（以 API 36 为例）
wget $MIRROR/platforms/android-36/platform-36_r02.zip
mkdir -p $ANDROID_HOME/platforms
unzip platform-36_r02.zip -d $ANDROID_HOME/platforms/
rm platform-36_r02.zip

# 下载 build-tools
wget $MIRROR/build-tools/36.0.0/build-tools_36.0.0-linux.zip
mkdir -p $ANDROID_HOME/build-tools
unzip build-tools_36.0.0-linux.zip -d $ANDROID_HOME/build-tools/
mv $ANDROID_HOME/build-tools/android-* $ANDROID_HOME/build-tools/36.0.0
rm build-tools_36.0.0-linux.zip
```

> **可选国内镜像站**（任选其一）：
>
> - 腾讯云：`https://mirrors.cloud.tencent.com/AndroidSDK`
> - 北外： `https://mirrors.bfsu.edu.cn/AndroidSDK`
> - 东软： `https://mirrors.neusoft.edu.cn/android/repository`
> - 清华： `https://mirrors.tuna.tsinghua.edu.cn/AndroidSDK`
> - 替换 `MIRROR` 变量即可切换镜像源。

无论用哪种方式下载，最终都需要接受许可证：

```bash
sdkmanager --licenses   # 全程选 y
```

---

## 第五步：Gradle 国内加速（阿里云镜像）

Gradle 下载依赖同样依赖 Google/Maven Central，建议配置国内镜像。在项目的 `build.gradle`（或 `settings.gradle`）顶层添加：

```groovy
// settings.gradle 或 build.gradle 顶层
pluginManagement {
    repositories {
        maven { url 'https://maven.aliyun.com/repository/public' }
        maven { url 'https://maven.aliyun.com/repository/google' }
        maven { url 'https://maven.aliyun.com/repository/gradle-plugin' }
        gradlePluginPortal()
        google()
        mavenCentral()
    }
}
dependencyResolutionManagement {
    repositories {
        maven { url 'https://maven.aliyun.com/repository/public' }
        maven { url 'https://maven.aliyun.com/repository/google' }
        google()
        mavenCentral()
    }
}
```

> 阿里云 Maven 镜像在国内速度最快。腾讯云、华为云也有 Maven 镜像可用，遇到下载失败可以切换尝试。

---

## 第六步：安装 VS Code 扩展

在 VS Code 中按 `Ctrl+Shift+X` 打开扩展面板，搜索安装以下扩展：

| 扩展名 | 用途 |
|--------|------|
| **Extension Pack for Java** (Microsoft) | Java 语言支持 |
| **Gradle for Java** (Microsoft) | Gradle 构建支持 |
| **Android** (由 adelphes 开发) | Android 项目支持、设备管理 |
| **Kotlin Language** (mathiasfrohlich) | Kotlin 语法高亮和智能提示 |
| **XML** (Red Hat) | XML 布局文件支持 |
| **Android iOS emulator** (Diemas Michiels) | 模拟器管理（可选） |

或者一行命令安装：

```bash
code --install-extension vscjava.vscode-java-pack
code --install-extension vscjava.vscode-gradle
code --install-extension adelphes.android-dev-ext
code --install-extension mathiasfrohlich.Kotlin
code --install-extension redhat.vscode-xml
code --install-extension diemasMichiels.emulate
```

---

## 第七步：创建 KVM（用于模拟器加速）

```bash
# 检查 CPU 是否支持虚拟化
egrep -c '(vmx|svm)' /proc/cpuinfo  # 输出 > 0 表示支持

# 安装 KVM
sudo apt install qemu-kvm libvirt-daemon-system libvirt-clients bridge-utils

# 将当前用户加入 kvm 组
sudo adduser $USER kvm

# 重新登录使组生效（或直接重启）
```

---

## 第八步：验证环境

```bash
# 验证 Java
java -version       # 17.0.x

# 验证 SDK 工具
adb --version       # 应显示较新版本
sdkmanager --version

# 验证环境变量
echo $ANDROID_HOME  # /home/你的用户名/Android/Sdk
```

---

## 第九步：创建或导入项目

**新建项目**（推荐用 Android Studio 的模板生成，或直接 clone）：
```bash
git clone https://github.com/android/nowinandroid.git  # 官方示例（Kotlin + Gradle）
```

在 VS Code 中打开项目目录，Gradle 扩展会自动识别 `build.gradle` 并开始构建。

---

## 注意事项

1. **不需要安装 Android Studio** — 纯 VS Code + CLI 工具完全可以开发。
2. 如果只做 **Flutter / React Native 开发**，可以跳过 `platforms` 和 `system-images`，只装 `platform-tools` 和 `build-tools`。
3. 需要模拟器时用命令行启动：`emulator -avd <avd名称>`（先要 `avdmanager create avd` 创建）。
4. 真机调试记得开启 **开发者选项 → USB 调试**，连接后 `adb devices` 检查。
