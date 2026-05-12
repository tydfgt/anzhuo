#ifndef AGVCONTROLLER_H
#define AGVCONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QList>
#include <QPair>

class AGVController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY speedChanged)
    Q_PROPERTY(double battery READ battery NOTIFY batteryChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(int row READ row NOTIFY positionChanged)
    Q_PROPERTY(int col READ col NOTIFY positionChanged)
    Q_PROPERTY(double heading READ heading NOTIFY headingChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)

public:
    explicit AGVController(QObject *parent = nullptr);

    double speed() const { return m_speed; }
    double battery() const { return m_battery; }
    QString status() const { return m_status; }
    int row() const { return m_row; }
    int col() const { return m_col; }
    double heading() const { return m_heading; }
    bool connected() const { return m_connected; }

    void setSpeed(double s);

    Q_INVOKABLE void moveForward();
    Q_INVOKABLE void moveBackward();
    Q_INVOKABLE void turnLeft();
    Q_INVOKABLE void turnRight();
    Q_INVOKABLE void emergencyStop();
    Q_INVOKABLE void connectAGV();
    Q_INVOKABLE void disconnectAGV();
    Q_INVOKABLE void setPaused(bool paused);

public slots:
    void onPathReceived(const QList<QPair<int,int>> &path);

signals:
    void speedChanged();
    void batteryChanged();
    void statusChanged();
    void positionChanged(int row, int col);
    void headingChanged();
    void connectedChanged();

private slots:
    void followPath();

private:
    double m_speed = 0.0;
    double m_battery = 87.5;
    QString m_status = QStringLiteral("待机");
    int m_row = 10;
    int m_col = 1;
    double m_heading = 0.0;
    bool m_connected = false;
    QList<QPair<int,int>> m_path;
    int m_pathIndex = 0;
    QTimer m_pathTimer;
    QTimer m_batteryTimer;

    void drainBattery();
};

#endif
