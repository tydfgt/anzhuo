

Based on the code map provided, I can see this repository contains two main projects:

1. **HelloWorld** - An Android Koltin project
2. **canzhuo** - A Qt for Android (QtDemo) project

Let me provide the README content:

---

# 安卓 (Android) 学习与开发项目

这是一个包含 Android 原生开发和 Qt for Android 开发的学习项目仓库。

## 项目结构

```
├── HelloWorld/          # Android Kotlin 原生项目
│   ├── app/            # 应用模块
│   └── build.gradle.kts # Gradle 构建配置
│
├── canzhuo/           # Qt for Android 项目
│   ├── main.cpp       # 程序入口
│   ├── mainwindow.*   # 主窗口
│   ├── subwindow.*    # 子窗口
│   └── QtDemo.pro     # Qt 项目文件
│
└── gtanzhuo/         # 其他相关配置
```

## 项目说明

### HelloWorld (Android Kotlin)

一个基础的 Android 应用示例，使用 Kotlin 语言开发，包含一个简单的 MainActivity。

- **语言**: Kotlin
- **最低 SDK**: API 21+
- **构建工具**: Gradle 9.4.0

### canzhuo (Qt for Android)

基于 Qt 框架的 Android 应用程序演示，包含多种常用 UI 组件的调用示例：

- **主窗口 (MainWindow)**: 
  - 打开子窗口
  - 显示对话框
  - 显示关于对话框
  
- **子窗口 (SubWindow)**:
  - 消息框 (MessageBox) 
  - 输入对话框 (InputDialog)
  - 颜色对话框 (ColorDialog)
  - 字体对话框 (FontDialog)

- **特性**: 
  - 支持 Android 平台部署
  - 包含 Qt6Android.jar 等必要的 Android 库

## 快速开始

### Android Kotlin 项目

1. 确保已安装 Android Studio 或配置好 Android SDK
2. 使用 Android Studio 打开 `HelloWorld` 目录
3. 同步 Gradle 项目
4. 运行或构建 APK

```bash
cd HelloWorld
./gradlew assembleDebug
```

### Qt for Android 项目

需要配置 Qt for Android 开发环境：

1. 安装 Qt 6.x 开发环境
2. 安装 Android NDK
3. 使用 Qt Creator 打开 `canzhuo/QtDemo.pro`
4. 配置 Android 构建套件
5. 部署到设备或模拟器

## 环境要求

- **Android SDK**: API 21+
- **Gradle**: 9.4.0
- **Qt**: 6.x (用于 Qt 项目)
- **JDK**: 11+

## 许可证

本项目仅供学习交流使用。

---

本项目也包含一篇 **Ubuntu 22.04 + VS Code 安卓开发环境搭建指南** (`ubuntu-vscode-android-setup.md`)，详细介绍了在 Ubuntu 上搭建 Android 开发环境的方法，包括：

- Android SDK 安装与配置
- 中国大陆网络加速方案
- Gradle 阿里云镜像加速
- KVM 虚拟化配置
- VS Code 开发环境搭建