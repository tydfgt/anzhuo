#include "src/mjpegstreamer.h"

MjpegStreamer::MjpegStreamer(QObject *parent)
    : QObject(parent)
{
}

MjpegStreamer::~MjpegStreamer()
{
    m_alive.storeRelease(0);
    stop();
}

void MjpegStreamer::setUrl(const QString &url)
{
    if (m_url == url) return;
    m_url = url;
    emit urlChanged();
}

QImage MjpegStreamer::lastFrame() const
{
    QMutexLocker locker(&m_frameMutex);
    return m_frame;
}

void MjpegStreamer::start()
{
    if (m_streaming) return;

    QString host = m_url;
    quint16 port = 9990;
    int colonIdx = host.lastIndexOf(':');
    if (colonIdx > 0) {
        port = host.mid(colonIdx + 1).toUShort();
        host = host.left(colonIdx);
    }

    if (!m_socket) {
        m_socket = new QTcpSocket(this);
        connect(m_socket, &QTcpSocket::connected, this, &MjpegStreamer::onConnected);
        connect(m_socket, &QTcpSocket::readyRead, this, &MjpegStreamer::onReadyRead);
        connect(m_socket, &QTcpSocket::disconnected, this, &MjpegStreamer::onDisconnected);
        connect(m_socket, &QTcpSocket::errorOccurred, this, &MjpegStreamer::onSocketError);
    }

    m_buffer.clear();
    m_socket->connectToHost(host, port);
}

void MjpegStreamer::stop()
{
    if (m_socket) {
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState)
            m_socket->waitForDisconnected(1000);
    }
    setStreaming(false);
    m_buffer.clear();
    {
        QMutexLocker locker(&m_frameMutex);
        m_frame = QImage();
    }
}

void MjpegStreamer::onConnected()
{
    QString host = m_url;
    int colonIdx = host.lastIndexOf(':');
    if (colonIdx > 0) host = host.left(colonIdx);

    QByteArray req = QString("GET / HTTP/1.0\r\nHost: %1\r\n\r\n").arg(host).toUtf8();
    m_socket->write(req);
    setStreaming(true);
}

void MjpegStreamer::onReadyRead()
{
    if (!m_alive.loadAcquire()) return;
    m_buffer.append(m_socket->readAll());
    parseFrame();
}

void MjpegStreamer::parseFrame()
{
    while (true) {
        int startIdx = m_buffer.indexOf("\xff\xd8");
        if (startIdx < 0) {
            if (m_buffer.size() > 512 * 1024)
                m_buffer = m_buffer.right(1024);
            return;
        }

        int endIdx = m_buffer.indexOf("\xff\xd9", startIdx + 2);
        if (endIdx < 0) {
            if (startIdx > 0)
                m_buffer = m_buffer.mid(startIdx);
            if (m_buffer.size() > 1024 * 1024)
                m_buffer.clear();
            return;
        }

        QByteArray frameData = m_buffer.mid(startIdx, endIdx - startIdx + 2);
        m_buffer = m_buffer.mid(endIdx + 2);

        if (frameData.size() > 100) {
            QImage img;
            if (img.loadFromData(frameData, "JPEG")) {
                {
                    QMutexLocker locker(&m_frameMutex);
                    m_frame = img;
                }
                emit frameReady();
            }
        }
    }
}

void MjpegStreamer::onDisconnected()
{
    setStreaming(false);
}

void MjpegStreamer::onSocketError(QAbstractSocket::SocketError err)
{
    Q_UNUSED(err)
    setStreaming(false);
    emit error(m_socket ? m_socket->errorString() : QStringLiteral("Socket error"));
}

void MjpegStreamer::setStreaming(bool v)
{
    if (m_streaming == v) return;
    m_streaming = v;
    emit streamingChanged();
}
