#include "src/agvcontroller.h"

AGVController::AGVController(QObject *parent)
    : QObject(parent)
{
    m_pathTimer.setInterval(400);
    connect(&m_pathTimer, &QTimer::timeout, this, &AGVController::followPath);

    m_batteryTimer.setInterval(5000);
    connect(&m_batteryTimer, &QTimer::timeout, this, &AGVController::drainBattery);
}

void AGVController::setSpeed(double s)
{
    if (qFuzzyCompare(m_speed, s)) return;
    m_speed = s;
    emit speedChanged();
}

void AGVController::moveForward()
{
    if (!m_connected) return;
    m_status = QStringLiteral("前进");
    m_speed = 0.5;
    emit statusChanged();
    emit speedChanged();
}

void AGVController::moveBackward()
{
    if (!m_connected) return;
    m_status = QStringLiteral("后退");
    m_speed = 0.3;
    emit statusChanged();
    emit speedChanged();
}

void AGVController::turnLeft()
{
    if (!m_connected) return;
    m_heading = fmod(m_heading - 90.0 + 360.0, 360.0);
    m_status = QStringLiteral("左转");
    emit headingChanged();
    emit statusChanged();
}

void AGVController::turnRight()
{
    if (!m_connected) return;
    m_heading = fmod(m_heading + 90.0, 360.0);
    m_status = QStringLiteral("右转");
    emit headingChanged();
    emit statusChanged();
}

void AGVController::emergencyStop()
{
    m_speed = 0.0;
    m_status = QStringLiteral("紧急停止");
    m_pathTimer.stop();
    m_pathIndex = 0;
    m_path.clear();
    emit speedChanged();
    emit statusChanged();
}

void AGVController::connectAGV()
{
    m_connected = true;
    m_status = QStringLiteral("已连接");
    m_batteryTimer.start();
    emit connectedChanged();
    emit statusChanged();
}

void AGVController::disconnectAGV()
{
    m_connected = false;
    m_status = QStringLiteral("已断开");
    m_batteryTimer.stop();
    m_pathTimer.stop();
    m_speed = 0.0;
    emit connectedChanged();
    emit statusChanged();
    emit speedChanged();
}

void AGVController::onPathReceived(const QList<QPair<int,int>> &path)
{
    m_path = path;
    m_pathIndex = 0;
    m_pathTimer.start();
    m_status = QStringLiteral("导航中");
    emit statusChanged();
}

void AGVController::followPath()
{
    if (m_pathIndex >= m_path.size()) {
        m_pathTimer.stop();
        m_speed = 0.0;
        m_status = QStringLiteral("已到达");
        emit speedChanged();
        emit statusChanged();
        return;
    }
    auto next = m_path[m_pathIndex];
    m_row = next.first;
    m_col = next.second;
    m_speed = 0.5;
    m_pathIndex++;
    emit positionChanged(m_row, m_col);
    // navigationProgress emitted via navEngine
}

void AGVController::drainBattery()
{
    if (m_battery > 5.0) {
        m_battery -= 0.3;
        emit batteryChanged();
    }
}

void AGVController::setPaused(bool paused)
{
    if (paused) {
        m_pathTimer.stop();
        m_batteryTimer.stop();
    } else if (m_connected) {
        m_batteryTimer.start();
        if (m_pathIndex < m_path.size())
            m_pathTimer.start();
    }
}
