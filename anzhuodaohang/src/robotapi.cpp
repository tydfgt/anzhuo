#include "src/robotapi.h"
#include <QNetworkRequest>
#include <QUrl>
#include <QJsonParseError>
#include <QJsonArray>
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
        fetchAngularLinear();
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

// ── Fetch angular/linear velocity ──
void RobotAPI::fetchAngularLinear()
{
    if (m_token.isEmpty() || m_paused.loadAcquire() || !m_alive.loadAcquire()) return;
    QUrl url(m_baseUrl + "/yhs-robot/real_time_data/angular_linear");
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

        m_angle = d.value("angle").toDouble();
        auto lin = d.value("linear").toObject();
        m_linearVelX = lin.value("x").toDouble();
        m_linearVelY = lin.value("y").toDouble();
        m_linearVelZ = lin.value("z").toDouble();
        auto ang = d.value("angular").toObject();
        m_angularVelX = ang.value("x").toDouble();
        m_angularVelY = ang.value("y").toDouble();
        m_angularVelZ = ang.value("z").toDouble();

        emit velUpdated();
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

// ── Robot move (POST /cmd/robot_move, >10Hz loop) ──
void RobotAPI::startMove(double linearSpeed, double slipAngle, double angularSpeed)
{
    m_linearSpeed = linearSpeed;
    m_slipAngle = slipAngle;
    m_angularSpeed = angularSpeed;

    if (!m_moveTimer) {
        m_moveTimer = new QTimer(this);
        m_moveTimer->setInterval(80);  // ~12.5Hz
        connect(m_moveTimer, &QTimer::timeout, this, [this]() {
            if (m_token.isEmpty() || !m_alive.loadAcquire()) return;
            QJsonObject body, speed;
            speed["linearSpeed"] = m_linearSpeed;
            speed["slip_angle"] = m_slipAngle;
            speed["angularSpeed"] = m_angularSpeed;
            body["speed"] = speed;

            QUrl url(m_baseUrl + "/yhs-robot/cmd/robot_move");
            QNetworkRequest req(url);
            req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
            req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
            m_net->post(req, QJsonDocument(body).toJson());
        });
    }

    if (!m_moving) {
        m_moving = true;
        emit movingChanged();
        m_moveTimer->start();
    }
}

void RobotAPI::stopMove()
{
    if (m_moveTimer) m_moveTimer->stop();
    m_linearSpeed = 0;
    m_slipAngle = 0;
    m_angularSpeed = 0;
    // Send one final zero-velocity command
    QJsonObject body, speed;
    speed["linearSpeed"] = 0;
    speed["slip_angle"] = 0;
    speed["angularSpeed"] = 0;
    body["speed"] = speed;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/robot_move");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    m_net->post(req, QJsonDocument(body).toJson());

    if (m_moving) {
        m_moving = false;
        emit movingChanged();
    }
}

// ── Navigation points ──

void RobotAPI::savePosition(const QString &name, const QString &mapName,
                             int type, int moveType, bool markPoint,
                             double angle, int gridX, int gridY)
{
    if (m_token.isEmpty()) {
        setError("未连接机器人");
        emit commandResult("savePosition", false, "未连接");
        return;
    }
    QUrl url(m_baseUrl + "/yhs-robot/cmd/pos");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject body;
    body["name"] = name;
    body["mapName"] = mapName;
    body["type"] = type;
    body["moveType"] = moveType;
    body["markPoint"] = markPoint;
    if (!markPoint) {
        body["angle"] = angle;
        body["gridX"] = gridX;
        body["gridY"] = gridY;
    }

    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply, name]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        emit commandResult("savePosition", ok, name + ": " + msg);
    });
}

void RobotAPI::deletePosition(const QString &mapName, const QString &positionName)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/pos?map_name=" + QUrl::toPercentEncoding(mapName)
             + "&position_name=" + QUrl::toPercentEncoding(positionName));
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = m_net->deleteResource(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, positionName]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        emit commandResult("deletePosition", ok, positionName + ": " + msg);
    });
}

void RobotAPI::fetchPositionList(const QString &mapName, const QString &type)
{
    if (m_token.isEmpty()) return;
    QString path = "/yhs-robot/data/poslist?map_name=" + QUrl::toPercentEncoding(mapName);
    if (!type.isEmpty())
        path += "&type=" + QUrl::toPercentEncoding(type);
    QUrl url(m_baseUrl + path);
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
        m_positionList = obj.value("data").toVariant().toList();
        emit positionListUpdated();
    });
}

// ── Robot local status ──

void RobotAPI::fetchLocalStatus()
{
    if (m_token.isEmpty() || m_paused.loadAcquire() || !m_alive.loadAcquire()) return;
    QUrl url(m_baseUrl + "/yhs-robot/real_time_data/robot_local_status");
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
        auto d = obj.value("data").toObject();
        m_localX = d.value("x").toDouble();
        m_localY = d.value("y").toDouble();
        m_localAngle = d.value("angle").toDouble();
        m_localStatus = d.value("status").toInt();
        emit localStatusUpdated();
    });
}

// ── Task queue ──

void RobotAPI::startTaskQueue(bool loop, int loopCount, const QString &mapName,
                               const QString &queueName, const QVariantList &tasks)
{
    if (m_token.isEmpty()) {
        setError("未连接机器人");
        emit commandResult("startTaskQueue", false, "未连接");
        return;
    }
    QUrl url(m_baseUrl + "/yhs-robot/task_queue/start");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject body;
    body["loop"] = loop;
    body["loop_count"] = loop ? loopCount : 1;
    body["map_name"] = mapName;
    body["name"] = queueName;

    QJsonArray tasksArr;
    for (const auto &t : tasks) {
        auto obj = t.toJsonObject();
        QJsonObject taskObj;
        taskObj["name"] = "NavigationPointTask";
        QJsonObject startParam;
        startParam["map_name"] = obj.value("mapName").toString();
        startParam["position_name"] = obj.value("name").toString();
        taskObj["start_param"] = startParam;
        tasksArr.append(taskObj);
    }
    body["tasks"] = tasksArr;

    m_taskFinished = false;
    emit taskFinishedChanged();

    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        emit commandResult("startTaskQueue", ok, msg);
    });
}

void RobotAPI::pauseTaskQueue()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/task_queue/pause");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = reply->error() == QNetworkReply::NoError;
        emit commandResult("pauseTaskQueue", ok, ok ? "已暂停" : reply->errorString());
    });
}

void RobotAPI::resumeTaskQueue()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/task_queue/resume");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = reply->error() == QNetworkReply::NoError;
        emit commandResult("resumeTaskQueue", ok, ok ? "已恢复" : reply->errorString());
    });
}

void RobotAPI::checkTaskFinished()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/task_queue/task/is_finished");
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
        bool finished = obj.value("data").toBool(false);
        if (m_taskFinished != finished) {
            m_taskFinished = finished;
            emit taskFinishedChanged();
        }
    });
}

// ── Auto recharge ──

void RobotAPI::startRecharge(const QString &mapName, const QString &pointName)
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/recharge");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject body;
    body["map_name"] = mapName;
    body["point_name"] = pointName;

    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply, pointName]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = false;
        QString msg;
        if (reply->error() == QNetworkReply::NoError) {
            auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            ok = obj.value("successed").toBool(false);
            msg = obj.value("msg").toString();
        } else {
            msg = reply->errorString();
        }
        emit commandResult("startRecharge", ok, pointName + ": " + msg);
    });
}

void RobotAPI::fetchRechargeStatus()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/data/recharge/status");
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
        m_rechargeStatus = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
        emit rechargeStatusUpdated();
    });
}

void RobotAPI::disRecharge()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/dis_recharge");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = reply->error() == QNetworkReply::NoError;
        emit commandResult("disRecharge", ok, ok ? "已发送" : reply->errorString());
    });
}

void RobotAPI::fetchDisRechargeStatus()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/dis_recharge/status");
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
        m_disRechargeStatus = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
        emit disRechargeStatusUpdated();
    });
}

void RobotAPI::pauseRecharge()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/recharge/pause");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = reply->error() == QNetworkReply::NoError;
        emit commandResult("pauseRecharge", ok, ok ? "已暂停" : reply->errorString());
    });
}

void RobotAPI::resumeRecharge()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/recharge/resume");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = reply->error() == QNetworkReply::NoError;
        emit commandResult("resumeRecharge", ok, ok ? "已恢复" : reply->errorString());
    });
}

void RobotAPI::cancelRecharge()
{
    if (m_token.isEmpty()) return;
    QUrl url(m_baseUrl + "/yhs-robot/cmd/recharge/cancel");
    QNetworkRequest req(url);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_net->post(req, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (!m_alive.loadAcquire()) return;
        bool ok = reply->error() == QNetworkReply::NoError;
        emit commandResult("cancelRecharge", ok, ok ? "已取消" : reply->errorString());
    });
}

// ── Task chain persistence ──

void RobotAPI::saveTaskChain(const QString &json)
{
    QSettings settings("AGVNav", "AGVNav");
    settings.setValue("taskChainJson", json);
}

QString RobotAPI::loadTaskChain() const
{
    QSettings settings("AGVNav", "AGVNav");
    return settings.value("taskChainJson", "").toString();
}
