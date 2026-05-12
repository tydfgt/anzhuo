#include "apiclient.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>

PtzApiClient::PtzApiClient(QObject *parent)
    : QObject(parent), m_nam(new QNetworkAccessManager(this))
{
}

// ─── 设置后端地址 ────────────────────────
void PtzApiClient::setBaseUrl(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
}

QString PtzApiClient::baseUrl() const
{
    return QStringLiteral("http://%1:%2").arg(m_host).arg(m_port);
}

// ─── 统一 POST 控制 ──────────────────────
void PtzApiClient::postControl(const QJsonObject &body, const QString &actionName)
{
    QUrl url(baseUrl() + QStringLiteral("/api/control"));
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    QByteArray json = QJsonDocument(body).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = m_nam->post(req, json);

    connect(reply, &QNetworkReply::finished, this, [this, reply, actionName]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(reply->errorString());
            emit actionFinished(actionName, false);
            return;
        }

        // 解析响应
        QByteArray data = reply->readAll();
        QJsonObject obj = QJsonDocument::fromJson(data).object();
        bool success = obj.value(QStringLiteral("success")).toBool(false);
        emit actionFinished(actionName, success);
    });
}

// ─── GET 请求 ────────────────────────────
void PtzApiClient::doGet(const QString &path)
{
    QUrl url(baseUrl() + path);
    QNetworkRequest req(url);

    QNetworkReply *reply = m_nam->get(req);

    connect(reply, &QNetworkReply::finished, this, [this, reply, path]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(reply->errorString());
            emit actionFinished(path, false);
            return;
        }

        QByteArray data = reply->readAll();
        emit statusReceived(QString::fromUtf8(data));
        emit actionFinished(path, true);
    });
}

// ─── 方向 ────────────────────────────────
void PtzApiClient::ptzUp(int speed)
{
    postControl({{QStringLiteral("action"), QStringLiteral("up")},
                 {QStringLiteral("speed"), speed}},
                QStringLiteral("up"));
}

void PtzApiClient::ptzDown(int speed)
{
    postControl({{QStringLiteral("action"), QStringLiteral("down")},
                 {QStringLiteral("speed"), speed}},
                QStringLiteral("down"));
}

void PtzApiClient::ptzLeft(int speed)
{
    postControl({{QStringLiteral("action"), QStringLiteral("left")},
                 {QStringLiteral("speed"), speed}},
                QStringLiteral("left"));
}

void PtzApiClient::ptzRight(int speed)
{
    postControl({{QStringLiteral("action"), QStringLiteral("right")},
                 {QStringLiteral("speed"), speed}},
                QStringLiteral("right"));
}

void PtzApiClient::ptzStop()
{
    postControl({{QStringLiteral("action"), QStringLiteral("stop")}},
                QStringLiteral("stop"));
}

// ─── 变焦 ────────────────────────────────
void PtzApiClient::zoomIn()
{
    postControl({{QStringLiteral("action"), QStringLiteral("zoom_in")}},
                QStringLiteral("zoom_in"));
}

void PtzApiClient::zoomOut()
{
    postControl({{QStringLiteral("action"), QStringLiteral("zoom_out")}},
                QStringLiteral("zoom_out"));
}

// ─── 预置位 ──────────────────────────────
void PtzApiClient::gotoPreset(int num)
{
    postControl({{QStringLiteral("action"), QStringLiteral("call_preset")},
                 {QStringLiteral("preset"), num}},
                QStringLiteral("call_preset"));
}

void PtzApiClient::setPreset(int num)
{
    postControl({{QStringLiteral("action"), QStringLiteral("set_preset")},
                 {QStringLiteral("preset"), num}},
                QStringLiteral("set_preset"));
}

void PtzApiClient::delPreset(int num)
{
    postControl({{QStringLiteral("action"), QStringLiteral("clear_preset")},
                 {QStringLiteral("preset"), num}},
                QStringLiteral("clear_preset"));
}

// ─── 状态查询 ────────────────────────────
void PtzApiClient::queryStatus()
{
    doGet(QStringLiteral("/api/status"));
}
