#ifndef MJPEGSTREAMER_H
#define MJPEGSTREAMER_H

#include <QObject>
#include <QTcpSocket>
#include <QImage>
#include <QAtomicInt>
#include <QMutex>

class MjpegStreamer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool streaming READ streaming NOTIFY streamingChanged)
    Q_PROPERTY(QString url READ url WRITE setUrl NOTIFY urlChanged)

public:
    explicit MjpegStreamer(QObject *parent = nullptr);
    ~MjpegStreamer();

    bool streaming() const { return m_streaming; }
    QString url() const { return m_url; }
    void setUrl(const QString &url);

    QImage lastFrame() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();

signals:
    void frameReady();
    void streamingChanged();
    void urlChanged();
    void error(const QString &msg);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onSocketError(QAbstractSocket::SocketError err);

private:
    QTcpSocket *m_socket = nullptr;
    QString m_url = "192.168.1.104:9990";
    QImage m_frame;
    mutable QMutex m_frameMutex;
    bool m_streaming = false;
    QByteArray m_buffer;
    QAtomicInt m_alive{1};

    void parseFrame();
    void setStreaming(bool v);
};

#endif
