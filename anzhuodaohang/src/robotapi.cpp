#include "src/robotapi.h"
#include <QNetworkRequest>
#include <QUrl>
#include <QJsonParseError>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QDebug>

RobotAPI::RobotAPI(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(m_pollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, [this]() {
        if (m_paused.loadAcquire() || !m_alive.loadAcquire()) return;
        fetchStatus();
        fetchGps();
    });
}

RobotAPI::~RobotAPI()
{
    m_alive.storeRelease(0);
    m_pollTimer->stop();
}

void RobotAPI::setPaused(bool paused)
{
    m_paused.storeRelease(paused ? 1 : 0);
    if (paused) {
        m_pollTimer->stop();
        if (m_mapImageTimer) m_mapImageTimer->stop();
    } else if (m_connected) {
        m_pollTimer->start();
        if (m_mapping && m_mapImageTimer) m_mapImageTimer->start();
    }
}

void RobotAPI::setBaseUrl(const QString &url)
{
    if (m_baseUrl == url) return;
    m_baseUrl = url;
    emit baseUrlChanged();
}

void RobotAPI::setPollIntervalMs(int ms)
{
    if (m_pollIntervalMs == ms) return;
    m_pollIntervalMs = ms;
    m_pollTimer->setInterval(ms);
    emit pollIntervalMsChanged();
}

void RobotAPI::login(const QString &userCode, const QString &password)
{
    qDebug() << "login: userCode=" << userCode << "baseUrl=" << m_baseUrl;
    QUrl url(m_baseUrl + "/yhs-robot/auth/token");
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject body;
    body["userCode"] = userCode;
    body["password"] = password;

    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) {
            qDebug() << "login error:" << reply->errorString();
            setError(reply->errorString());
            emit loginFailed(m_lastError);
            return;
        }
        QJsonParseError parseErr;
        auto doc = QJsonDocument::fromJson(reply->readAll(), &parseErr);
        if (parseErr.error != QJsonParseError::NoError) {
            qDebug() << "login JSON parse error:" << parseErr.errorString();
            setError("JSON parse error: " + parseErr.errorString());
            emit loginFailed(m_lastError);
            return;
        }
        auto obj = doc.object();
        qDebug() << "login response:" << obj.value("successed").toBool() << obj.value("msg").toString();
        if (!obj.value("successed").toBool(false)) {
            setError("Login failed: " + obj.value("msg").toString());
            emit loginFailed(m_lastError);
            return;
        }
        QString tok = obj.value("data").toString();
        if (tok.isEmpty())
            tok = obj.value("data").toObject().value("token").toString();
        if (tok.isEmpty()) {
            setError("No token in response");
            emit loginFailed(m_lastError);
            return;
        }
        m_token = tok;
        m_connected = true;
        qDebug() << "login success, token:" << tok.left(10) << "...";
        emit tokenChanged();
        emit connectedChanged();
        emit loginSuccess();

        if (!m_paused.loadAcquire())
            m_pollTimer->start();
        fetchStatus();
    });
}

void RobotAPI::logout()
{
    m_pollTimer->stop();
    m_connected = false;
    m_token.clear();
    emit connectedChanged();
    emit tokenChanged();
}

void RobotAPI::fetchStatus()
{
    if (m_token.isEmpty() || m_paused.loadAcquire() || !m_alive.loadAcquire()) return;

    QUrl url(m_baseUrl + "/yhs-robot/real_time_data/robot_hardware_status");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    if (m_pendingReply) {
        m_pendingReply->abort();
        m_pendingReply->deleteLater();
    }
    m_pendingReply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (m_pendingReply == reply) m_pendingReply = nullptr;
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) {
            setError(reply->errorString());
            return;
        }
        QJsonParseError parseErr;
        auto doc = QJsonDocument::fromJson(reply->readAll(), &parseErr);
        if (parseErr.error != QJsonParseError::NoError) return;
        auto obj = doc.object();
        if (!obj.value("successed").toBool(false)) return;
        auto d = obj.value("data").toObject();

        m_batteryPercentage = d.value("battery_percentage").toDouble();
        m_worldX = d.value("world_x").toDouble();
        m_worldY = d.value("world_y").toDouble();
        m_theta = d.value("theta").toDouble();
        m_emergencyStop = d.value("emergency_stop").toBool();
        m_lidar = d.value("lidar").toBool();
        m_imu = d.value("imu").toBool();
        m_odom = d.value("odom").toBool();
        m_gps = d.value("gps").toBool();
        m_anticollision = d.value("anticollision").toInt();
        m_currentWorking = d.value("current_working").toInt();
        m_ultrasonic = d.value("ultrasonic").toInt();
        m_ultrasonicNum = d.value("ultrasonic_num").toInt();
        m_ultrasonicGetObs = d.value("ultrasonic_get_obs").toInt();
        m_cameraNum = d.value("camera_num").toInt();
        m_charge = d.value("charge").toInt();
        m_error = d.value("error").toInt();
        m_io = d.value("io").toInt();
        m_rechargeRes = d.value("recharge_res").toInt();
        m_type = d.value("type").toInt();
        m_lidarNum = d.value("lidar_num").toInt();
        m_gpsNum = d.value("gps_num").toInt();
        m_mapName = d.value("map_name").toString();
        m_currentMapName = d.value("current_map_name").toString();
        m_mapScanEx = d.value("map_scan_ex").toBool();

        emit statusUpdated();
    });
}

void RobotAPI::fetchGps()
{
    if (m_token.isEmpty() || m_paused.loadAcquire() || !m_alive.loadAcquire()) return;

    QUrl url(m_baseUrl + "/yhs-robot/real_time_data/gps");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) return;
        QJsonParseError parseErr;
        auto doc = QJsonDocument::fromJson(reply->readAll(), &parseErr);
        if (parseErr.error != QJsonParseError::NoError) return;
        auto obj = doc.object();
        if (!obj.value("successed").toBool(false)) return;
        auto d = obj.value("data").toObject();

        m_gpsLatitude = d.value("latitude").toDouble();
        m_gpsLongitude = d.value("longitude").toDouble();
        m_gpsAltitude = d.value("altitude").toDouble();
        m_gpsYaw = d.value("yaw").toDouble();
        m_gpsStatus = d.value("status").toInt();
        m_gpsService = d.value("service").toInt();

        emit gpsUpdated();
    });
}

void RobotAPI::setError(const QString &err)
{
    m_lastError = err;
    emit lastErrorChanged();
}

void RobotAPI::beginMap(const QString &mapName)
{
    if (m_token.isEmpty()) {
        setError("未连接机器人，请先登录");
        emit commandResult("beginMap", false, "未连接机器人");
        return;
    }
    qDebug() << "beginMap:" << mapName;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/begin_map?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply, mapName]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto obj = doc.object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        qDebug() << "beginMap result: ok=" << ok << "msg=" << msg;
        if (ok) {
            m_mapping = true;
            m_mappingMapName = mapName;
            emit mappingChanged();
            if (!m_mapImageTimer) {
                m_mapImageTimer = new QTimer(this);
                connect(m_mapImageTimer, &QTimer::timeout, this, &RobotAPI::refreshMapImage);
            }
            m_mapImageTimer->setInterval(300);
            m_mapImageTimer->start();
            refreshMapImage();
        }
        emit commandResult("beginMap", ok, msg);
    });
}

void RobotAPI::stopScanMap()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/async_stop_scan_map");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto obj = doc.object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        if (ok) {
            m_mapping = false;
            if (m_mapImageTimer) m_mapImageTimer->stop();
            emit mappingChanged();
        }
        emit commandResult("stopScanMap", ok, msg);
    });
}

void RobotAPI::cancelScanMap()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/cancel_scan_map");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto obj = doc.object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        if (ok) {
            m_mapping = false;
            if (m_mapImageTimer) m_mapImageTimer->stop();
            emit mappingChanged();
        }
        emit commandResult("cancelScanMap", ok, msg);
    });
}

void RobotAPI::refreshMapImage()
{
    if (m_token.isEmpty() || !m_alive.loadAcquire()) return;
    QUrl url(m_baseUrl + "/yhs-robot/real_time_data/file_map");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) return;

        QByteArray data = reply->readAll();
        if (data.isEmpty()) return;

        QJsonParseError parseErr;
        auto doc = QJsonDocument::fromJson(data, &parseErr);
        if (parseErr.error != QJsonParseError::NoError) return;

        auto obj = doc.object();
        if (!obj.value("successed").toBool(false)) return;

        auto d = obj.value("data").toObject();
        QString b64 = d.value("py/b64").toString();
        if (b64.isEmpty()) return;

        // Use data: URI directly – no file I/O, works on Android
        m_mapImageUrl = QStringLiteral("data:image/png;base64,") + b64;
        emit mapImageUrlChanged();
    });
}

void RobotAPI::fetchMapList()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/data/list_maps");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) return;
        auto doc = QJsonDocument::fromJson(reply->readAll());
        auto obj = doc.object();
        if (!obj.value("successed").toBool(false)) return;

        m_mapList = obj.value("data").toVariant().toList();
        emit mapListUpdated();
    });
}

void RobotAPI::fetchMapPng(const QString &mapName)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/data/get_map_png?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) return;

        QByteArray raw = reply->readAll();
        if (raw.isEmpty()) return;

        // get_map_png returns JSON: {"data":"<base64>", ...}
        // Try direct base64 image first (if raw PNG), then parse JSON
        QJsonParseError parseErr;
        auto doc = QJsonDocument::fromJson(raw, &parseErr);
        if (parseErr.error == QJsonParseError::NoError) {
            auto obj = doc.object();
            QString b64 = obj.value("data").toString();
            if (!b64.isEmpty()) {
                m_mapImageUrl = QStringLiteral("data:image/png;base64,") + b64;
                emit mapImageUrlChanged();
                return;
            }
        }

        // Fallback: assume raw PNG bytes
        m_mapImageUrl = QStringLiteral("data:image/png;base64,") + QString::fromUtf8(raw.toBase64());
        emit mapImageUrlChanged();
    });
}

void RobotAPI::fetchSingleMapInfo(const QString &mapName)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/data/single_map_info?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) return;
        // For now just forward as commandResult with the raw JSON
        auto doc = QJsonDocument::fromJson(reply->readAll());
        emit commandResult("singleMapInfo", doc.object().value("successed").toBool(false),
                           QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
    });
}

void RobotAPI::fetchUseMap()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/use_map");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) return;
        auto doc = QJsonDocument::fromJson(reply->readAll());
        auto obj = doc.object();
        if (!obj.value("successed").toBool(false)) return;
        m_useMap = obj.value("data").toString();
        if (m_useMap.isEmpty())
            m_useMap = obj.value("data").toObject().value("map_name").toString();
        emit useMapChanged();
    });
}

void RobotAPI::deleteMap(const QString &mapName)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/delete_map?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply, mapName]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto obj = doc.object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        emit commandResult("deleteMap", ok, msg);
        if (ok) fetchMapList();
    });
}

// ── Switch map (POST use_map?map_name=...) ──
void RobotAPI::switchMap(const QString &mapName)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/use_map?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply, mapName]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false; QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else { msg = reply->errorString(); }
        if (ok) { m_useMap = mapName; emit useMapChanged(); }
        emit commandResult("switchMap", ok, msg);
    });
}

// ── Get obstacle data (GET /obstacle?map_name=...) ──
void RobotAPI::getObstacle(const QString &mapName)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/obstacle?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        if (reply->error() != QNetworkReply::NoError) return;
        QByteArray data = reply->readAll();
        if (data.isEmpty()) return;
        m_obstacleData = QString::fromUtf8(data);
        emit obstacleDataChanged();
    });
}

// ── Set obstacle data (POST /obstacle?map_name=...) ──
void RobotAPI::setObstacle(const QString &mapName, const QString &json)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/obstacle?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_net->post(req, json.toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false; QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else { msg = reply->errorString(); }
        emit commandResult("setObstacle", ok, msg);
    });
}

// ── Edit map (POST /cmd/edit_map?map_name=...) ──
void RobotAPI::editMap(const QString &mapName, const QString &json)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/edit_map?map_name=" + QUrl::toPercentEncoding(mapName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_net->post(req, json.toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false; QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else { msg = reply->errorString(); }
        emit commandResult("editMap", ok, msg);
    });
}
