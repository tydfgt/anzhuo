QT += core gui quick quickcontrols2 widgets network location positioning

TARGET = AGVNav
TEMPLATE = app

CONFIG += c++17
CONFIG += qtquickcompiler

SOURCES += \
    src/main.cpp \
    src/mapgridmodel.cpp \
    src/agvcontroller.cpp \
    src/navigationengine.cpp \
    src/robotapi.cpp

HEADERS += \
    src/mapgridmodel.h \
    src/agvcontroller.h \
    src/navigationengine.h \
    src/robotapi.h

RESOURCES += \
    resources.qrc

# Android settings
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

target.path = /usr/lib
INSTALLS += target