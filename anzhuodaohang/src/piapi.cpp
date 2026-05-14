#include "src/piapi.h"
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonArray>

PiAPI::PiAPI(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
}

PiAPI::~PiAPI()
{
    m_alive.storeRelease(0);
}

void PiAPI::setBaseUrl(const QString &url)
{
    if (m_baseUrl == url) return;
    m_baseUrl = url;
    emit baseUrlChanged();
}

// ── Helpers ──

void PiAPI::sendGet(const QString &path, std::function<void(QJsonObject)> cb)
{
    QUrl url(m_baseUrl + path);
    QNetworkRequest req(url);
    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, cb]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        QJsonObject obj;
        if (reply->error() == QNetworkReply::NoError) {
            obj = QJsonDocument::fromJson(reply->readAll()).object();
        }
        cb(obj);
    });
}

void PiAPI::sendPost(const QString &path, const QJsonObject &body, std::function<void(QJsonObject)> cb)
{
    QUrl url(m_baseUrl + path);
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply, cb]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        QJsonObject obj;
        if (reply->error() == QNetworkReply::NoError) {
            obj = QJsonDocument::fromJson(reply->readAll()).object();
        }
        cb(obj);
    });
}

void PiAPI::sendPostEmpty(const QString &path, std::function<void(QJsonObject)> cb)
{
    QUrl url(m_baseUrl + path);
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply, cb]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        QJsonObject obj;
        if (reply->error() == QNetworkReply::NoError) {
            obj = QJsonDocument::fromJson(reply->readAll()).object();
        }
        cb(obj);
    });
}

// ── GPIO ──

void PiAPI::gpioOn(int pin)
{
    sendPostEmpty(QString("/api/gpio/%1/on").arg(pin), [this, pin](QJsonObject obj) {
        bool ok = obj.value("success").toBool(false);
        if (ok) {
            if (pin == 22) { m_gpio22 = true; emit gpioStatusUpdated(); }
            else if (pin == 27) { m_gpio27 = true; emit gpioStatusUpdated(); }
        }
        emit commandResult(QString("gpio%1_on").arg(pin), ok, obj.value("message").toString());
    });
}

void PiAPI::gpioOff(int pin)
{
    sendPostEmpty(QString("/api/gpio/%1/off").arg(pin), [this, pin](QJsonObject obj) {
        bool ok = obj.value("success").toBool(false);
        if (ok) {
            if (pin == 22) { m_gpio22 = false; emit gpioStatusUpdated(); }
            else if (pin == 27) { m_gpio27 = false; emit gpioStatusUpdated(); }
        }
        emit commandResult(QString("gpio%1_off").arg(pin), ok, obj.value("message").toString());
    });
}

void PiAPI::fetchGpioStatus()
{
    sendGet("/api/gpio/status", [this](QJsonObject obj) {
        if (!obj.value("success").toBool(false)) return;
        auto data = obj.value("data").toObject();
        auto pins = data.value("pins").toArray();
        for (const auto &v : pins) {
            auto p = v.toObject();
            int pin = p.value("pin").toInt();
            bool high = p.value("state").toString() == "HIGH";
            if (pin == 22) m_gpio22 = high;
            else if (pin == 27) m_gpio27 = high;
        }
        emit gpioStatusUpdated();
    });
}

// ── Camera PTZ ──

void PiAPI::cameraPtz(const QString &action)
{
    sendGet(QString("/api/camera/ptz/%1").arg(action), [this, action](QJsonObject obj) {
        bool ok = obj.value("ok").toBool(false);
        // Track light/wiper state
        if (action == "light_on") { m_lightOn = true; emit lightStatusChanged(); }
        else if (action == "light_off") { m_lightOn = false; emit lightStatusChanged(); }
        else if (action == "wiper_on") { m_wiperOn = true; emit wiperStatusChanged(); }
        else if (action == "wiper_off") { m_wiperOn = false; emit wiperStatusChanged(); }
        emit commandResult("cameraPtz_" + action, ok, obj.value("response").toString());
    });
}

void PiAPI::cameraPresetSet(int idx)
{
    sendGet(QString("/api/camera/preset/set?idx=%1").arg(idx), [this, idx](QJsonObject obj) {
        bool ok = obj.value("ok").toBool(false);
        emit commandResult("cameraPresetSet", ok, QString("idx=%1").arg(idx));
    });
}

void PiAPI::cameraPresetGoto(int idx)
{
    sendGet(QString("/api/camera/preset/goto?idx=%1").arg(idx), [this, idx](QJsonObject obj) {
        bool ok = obj.value("ok").toBool(false);
        emit commandResult("cameraPresetGoto", ok, QString("idx=%1").arg(idx));
    });
}

void PiAPI::fetchCameraPosition()
{
    sendGet("/api/camera/position", [this](QJsonObject obj) {
        if (!obj.value("ok").toBool(false)) return;
        m_cameraPan = obj.value("pan").toInt();
        m_cameraTilt = obj.value("tilt").toInt();
        m_cameraZoom = obj.value("zoom").toInt();
        emit cameraPositionUpdated();
    });
}

// ── Camera capture & upload ──

void PiAPI::cameraCapture()
{
    sendPost("/api/camera/scan/capture", QJsonObject(), [this](QJsonObject obj) {
        bool ok = obj.value("ok").toBool(false);
        QString file = obj.value("file").toString();
        emit captureResult(ok, file);
        emit commandResult("cameraCapture", ok, file);
    });
}

void PiAPI::cameraArrive(const QString &pointName)
{
    QUrl url(m_baseUrl + "/api/camera/scan/arrive");
    QUrlQuery query;
    query.addQueryItem("point", pointName);
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply, pointName]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("ok").toBool(false);
            msg = obj.value("point").toString();
        } else {
            msg = reply->errorString();
        }
        emit commandResult("cameraArrive", ok, pointName + ": " + msg);
    });
}

// ── Audio ──

void PiAPI::fetchAudioDevices()
{
    sendGet("/api/audio/devices", [this](QJsonObject obj) {
        auto devs = obj.value("devices").toArray();
        auto cur = obj.value("current").toObject();
        QVariantList deviceList;
        for (const auto &v : devs) {
            deviceList.append(v.toVariant());
        }
        QVariantMap currentMap = cur.toVariantMap();
        emit audioDevicesResult(deviceList, currentMap);
    });
}

void PiAPI::selectAudioDevice(const QString &deviceId)
{
    QJsonObject body;
    body["device_id"] = deviceId;
    sendPost("/api/audio/device", body, [this](QJsonObject obj) {
        bool ok = obj.value("status").toString() == "ok";
        emit commandResult("selectAudioDevice", ok, obj.value("device").toObject().value("device_name").toString());
    });
}

void PiAPI::setAudioVolume(double volume)
{
    QJsonObject body;
    body["volume"] = volume;
    sendPost("/api/audio/volume", body, [this, volume](QJsonObject obj) {
        bool ok = obj.value("status").toString() == "ok";
        emit commandResult("setAudioVolume", ok, QString::number(volume));
    });
}

void PiAPI::stopAudio()
{
    sendPost("/api/audio/stop", QJsonObject(), [this](QJsonObject obj) {
        bool ok = obj.value("status").toString() == "ok";
        emit commandResult("stopAudio", ok, "");
    });
}

void PiAPI::fetchAudioStatus()
{
    sendGet("/api/audio/status", [this](QJsonObject obj) {
        QVariantMap status;
        status["player"] = obj.value("player").toVariant();
        status["connections"] = obj.value("connections").toVariant();
        emit audioStatusResult(status);
    });
}
