cmake_minimum_required(VERSION 3.16)
project(PtzController VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# ── Qt 路径：支持 Android 交叉编译 ────────
if(ANDROID)
    # Android 构建：用 android-arm64-v8a 的 Qt
    # 命令行需传入:
    #   -DCMAKE_PREFIX_PATH=/home/cedar/Qt/6.8.3/android_arm64_v8a
    #   -DQT_HOST_PATH=/home/cedar/Qt/6.8.3/gcc_64
    set(QT_HOST_PATH /home/cedar/Qt/6.8.3/gcc_64 CACHE PATH "Host Qt path for tools")
else()
    set(CMAKE_PREFIX_PATH /home/cedar/Qt/6.8.3/gcc_64)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

# ── 可执行文件 ──────────────────────────
qt_add_executable(ptz_controller
    main.cpp
    apiclient.h
    apiclient.cpp
    mainwindow.h
    mainwindow.cpp
)

target_link_libraries(ptz_controller PRIVATE
    Qt6::Widgets
    Qt6::Network
)

# ── Android APK 部署配置 ────────────────
if(ANDROID)
    set_target_properties(ptz_controller PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/android"
    )
endif()

