#ifndef AUDIOSTREAMER_H
#define AUDIOSTREAMER_H

#include <QObject>
#include <QAudioSource>
#include <QAudioFormat>
#include <QIODevice>
#include <QWebSocket>
#include <QAtomicInt>

class AudioStreamer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool streaming READ streaming NOTIFY streamingChanged)
    Q_PROPERTY(QString wsUrl READ wsUrl WRITE setWsUrl NOTIFY wsUrlChanged)

public:
    explicit AudioStreamer(QObject *parent = nullptr);
    ~AudioStreamer();

    bool streaming() const { return m_streaming; }
    QString wsUrl() const { return m_wsUrl; }
    void setWsUrl(const QString &url);

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();

signals:
    void streamingChanged();
    void wsUrlChanged();
    void error(const QString &msg);

private slots:
    void onWsConnected();
    void onWsDisconnected();
    void onWsError();
    void onAudioReadyRead();

private:
    QAudioSource *m_audioSource = nullptr;
    QIODevice *m_audioDevice = nullptr;
    QWebSocket *m_webSocket = nullptr;
    QString m_wsUrl = "ws://192.168.1.104:5003/ws";
    bool m_streaming = false;
    QAtomicInt m_alive{1};
};

#endif
