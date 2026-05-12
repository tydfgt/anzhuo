#ifndef APICLIENT_H
#define APICLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>

// ──────────────────────────────────────────
// PtzApiClient — PELCO-D 云台 REST API 客户端
// 后端实际 API: POST /api/control (统一控制)
//                GET  /api/status   (连接状态)
// 基础地址: http://<host>:5003
// ──────────────────────────────────────────
class PtzApiClient : public QObject
{
    Q_OBJECT

public:
    explicit PtzApiClient(QObject *parent = nullptr);

    /// 设置后端服务器的 IP / 端口
    void setBaseUrl(const QString &host, quint16 port = 5003);
    QString baseUrl() const;

    // ─── 方向控制 (speed 默认 100，范围 1-255) ──
    void ptzUp(int speed = 100);
    void ptzDown(int speed = 100);
    void ptzLeft(int speed = 100);
    void ptzRight(int speed = 100);
    void ptzStop();

    // ─── 变焦 ────────────────────────────
    void zoomIn();
    void zoomOut();

    // ─── 预置位 (1-255) ──────────────────
    void gotoPreset(int num);
    void setPreset(int num);
    void delPreset(int num);

    // ─── 状态查询 ────────────────────────
    void queryStatus();

signals:
    /// 状态 JSON
    void statusReceived(const QString &json);

    /// 通用操作完成通知
    void actionFinished(const QString &action, bool success);

    /// 网络错误
    void errorOccurred(const QString &msg);

private:
    void postControl(const QJsonObject &body, const QString &actionName);
    void doGet(const QString &path);

    QNetworkAccessManager *m_nam = nullptr;
    QString m_host = QStringLiteral("127.0.0.1");
    quint16 m_port = 5003;
};

#endif // APICLIENT_H
