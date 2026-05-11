# Android Learning and Development Projects

This is a learning repository containing both native Android development and Qt for Android development projects.

## Project Structure

```
├── HelloWorld/          # Native Android Kotlin project
│   ├── app/            # Application module
│   └── build.gradle.kts # Gradle build configuration
│
├── canzhuo/           # Qt for Android project
│   ├── main.cpp       # Program entry point
│   ├── mainwindow.*   # Main window
│   ├── subwindow.*    # Sub-window
│   └── QtDemo.pro     # Qt project file
│
└── gtanzhuo/         # Other related configurations
```

## Project Description

### HelloWorld (Android Kotlin)

A basic Android application example developed in Kotlin, featuring a simple MainActivity.

- **Language**: Kotlin
- **Minimum SDK**: API 21+
- **Build Tool**: Gradle 9.4.0

### canzhuo (Qt for Android)

A demonstration Android application built using the Qt framework, showcasing examples of common UI components:

- **Main Window (MainWindow)**:
  - Open sub-window
  - Display dialog boxes
  - Show about dialog

- **Sub-window (SubWindow)**:
  - Message box (MessageBox)
  - Input dialog (InputDialog)
  - Color dialog (ColorDialog)
  - Font dialog (FontDialog)

- **Features**:
  - Supports deployment on Android platform
  - Includes necessary Android libraries such as Qt6Android.jar

## Quick Start

### Android Kotlin Project

1. Ensure Android Studio or the Android SDK is installed
2. Open the `HelloWorld` directory in Android Studio
3. Sync the Gradle project
4. Run or build the APK

```bash
cd HelloWorld
./gradlew assembleDebug
```

### Qt for Android Project

Configure the Qt for Android development environment:

1. Install Qt 6.x development environment
2. Install Android NDK
3. Open `canzhuo/QtDemo.pro` in Qt Creator
4. Configure the Android build kit
5. Deploy to a device or emulator

## System Requirements

- **Android SDK**: API 21+
- **Gradle**: 9.4.0
- **Qt**: 6.x (for Qt project)
- **JDK**: 11+

## License

This project is intended solely for learning and educational purposes.

---

This repository also includes a guide titled **"Ubuntu 22.04 + VS Code Android Development Environment Setup"** (`ubuntu-vscode-android-setup.md`), which details how to set up an Android development environment on Ubuntu, including:

- Installation and configuration of Android SDK
- Network acceleration solutions for China
- Alibaba Cloud mirror acceleration for Gradle
- KVM virtualization configuration
- Setup of VS Code development environment