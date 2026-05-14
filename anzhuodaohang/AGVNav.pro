QT += core gui quick quickcontrols2 widgets network location positioning multimedia websockets

TARGET = AGVNav
TEMPLATE = app

CONFIG += c++17
CONFIG += qtquickcompiler

SOURCES += \
    src/main.cpp \
    src/mapgridmodel.cpp \
    src/agvcontroller.cpp \
    src/navigationengine.cpp \
    src/robotapi.cpp \
    src/piapi.cpp \
    src/mjpegstreamer.cpp \
    src/mjpegvideoitem.cpp \
    src/audiostreamer.cpp

HEADERS += \
    src/mapgridmodel.h \
    src/agvcontroller.h \
    src/navigationengine.h \
    src/robotapi.h \
    src/piapi.h \
    src/mjpegstreamer.h \
    src/mjpegvideoitem.h \
    src/audiostreamer.h

RESOURCES += \
    resources.qrc

# Android settings
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

target.path = /usr/lib
INSTALLS += target