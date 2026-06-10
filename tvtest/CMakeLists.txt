cmake_minimum_required(VERSION 3.16)
project(XunJianTV VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt6 配置
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUICC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
)

# 创建可执行目标
qt_add_executable(XunJianTV MANUAL_FINALIZATION
    main.cpp
)

# 将 QML 和图片打包进 Qt 资源系统（必须在 qt_add_executable 之后）
qt_add_resources(XunJianTV "qml_and_assets"
    PREFIX "/"
    FILES
        main.qml
        hengbanlogo.png
)

# Android 特定配置（必须在 qt_finalize_executable 之前！）
if(ANDROID)
    set_target_properties(XunJianTV PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 28
        QT_ANDROID_VERSION_NAME "1.0.0"
        QT_ANDROID_VERSION_CODE 1
    )
endif()

target_link_libraries(XunJianTV PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

qt_finalize_executable(XunJianTV)
