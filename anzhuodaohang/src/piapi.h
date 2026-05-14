#ifndef PIAPI_H
#define PIAPI_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QAtomicInt>
#include <functional>

class PiAPI : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString baseUrl READ baseUrl WRITE setBaseUrl NOTIFY baseUrlChanged)
    Q_PROPERTY(int cameraPan READ cameraPan NOTIFY cameraPositionUpdated)
    Q_PROPERTY(int cameraTilt READ cameraTilt NOTIFY cameraPositionUpdated)
    Q_PROPERTY(int cameraZoom READ cameraZoom NOTIFY cameraPositionUpdated)
    Q_PROPERTY(bool gpio22 READ gpio22 NOTIFY gpioStatusUpdated)
    Q_PROPERTY(bool gpio27 READ gpio27 NOTIFY gpioStatusUpdated)
    Q_PROPERTY(bool lightOn READ lightOn NOTIFY lightStatusChanged)
    Q_PROPERTY(bool wiperOn READ wiperOn NOTIFY wiperStatusChanged)

public:
    explicit PiAPI(QObject *parent = nullptr);
    ~PiAPI();

    QString baseUrl() const { return m_baseUrl; }
    void setBaseUrl(const QString &url);
    int cameraPan() const { return m_cameraPan; }
    int cameraTilt() const { return m_cameraTilt; }
    int cameraZoom() const { return m_cameraZoom; }
    bool gpio22() const { return m_gpio22; }
    bool gpio27() const { return m_gpio27; }
    bool lightOn() const { return m_lightOn; }
    bool wiperOn() const { return m_wiperOn; }

    // GPIO - push rod control (22=up, 27=down)
    Q_INVOKABLE void gpioOn(int pin);
    Q_INVOKABLE void gpioOff(int pin);
    Q_INVOKABLE void fetchGpioStatus();

    // Camera PTZ
    Q_INVOKABLE void cameraPtz(const QString &action);
    Q_INVOKABLE void cameraPresetSet(int idx);
    Q_INVOKABLE void cameraPresetGoto(int idx);
    Q_INVOKABLE void fetchCameraPosition();

    // Camera capture & upload
    Q_INVOKABLE void cameraCapture();
    Q_INVOKABLE void cameraArrive(const QString &pointName);

    // Audio
    Q_INVOKABLE void fetchAudioDevices();
    Q_INVOKABLE void selectAudioDevice(const QString &deviceId);
    Q_INVOKABLE void setAudioVolume(double volume);
    Q_INVOKABLE void stopAudio();
    Q_INVOKABLE void fetchAudioStatus();

signals:
    void baseUrlChanged();
    void cameraPositionUpdated();
    void gpioStatusUpdated();
    void lightStatusChanged();
    void wiperStatusChanged();
    void commandResult(const QString &cmd, bool ok, const QString &msg);
    void captureResult(bool ok, const QString &file);
    void audioDevicesResult(const QVariantList &devices, const QVariantMap &current);
    void audioStatusResult(const QVariantMap &status);

private:
    QNetworkAccessManager *m_net;
    QString m_baseUrl = "http://192.168.1.104:5003";
    int m_cameraPan = 0, m_cameraTilt = 0, m_cameraZoom = 0;
    bool m_gpio22 = false, m_gpio27 = false;
    bool m_lightOn = false, m_wiperOn = false;
    QAtomicInt m_alive{1};

    void sendGet(const QString &path, std::function<void(QJsonObject)> cb);
    void sendPost(const QString &path, const QJsonObject &body, std::function<void(QJsonObject)> cb);
    void sendPostEmpty(const QString &path, std::function<void(QJsonObject)> cb);
};

#endif
