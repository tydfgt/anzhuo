#!/bin/bash
# Qt Demo 启动脚本 - 临时绕过 MIUI 无障碍死锁
# 用法: ./launch.sh

PKG="org.qtproject.example.QtDemo"
ACT="org.qtproject.example.NoA11yActivity"

# 备份当前无障碍服务
OLD=$(adb shell settings get secure enabled_accessibility_services 2>/dev/null | tr -d '\r')

echo "1. 临时关闭无障碍..."
adb shell settings put secure enabled_accessibility_services "" 2>/dev/null
adb shell settings put secure accessibility_enabled 0 2>/dev/null

echo "2. 启动 APP..."
adb shell am start -n $PKG/$ACT

sleep 2

echo "3. 恢复无障碍..."
adb shell settings put secure accessibility_enabled 1 2>/dev/null
adb shell settings put secure enabled_accessibility_services "$OLD" 2>/dev/null

echo "完成!"
