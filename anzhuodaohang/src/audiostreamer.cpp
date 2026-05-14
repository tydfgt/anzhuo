#include "src/audiostreamer.h"
#include <QMediaDevices>
#include <QDebug>

AudioStreamer::AudioStreamer(QObject *parent)
    : QObject(parent)
{
}

AudioStreamer::~AudioStreamer()
{
    m_alive.storeRelease(0);
    stop();
}

void AudioStreamer::setWsUrl(const QString &url)
{
    if (m_wsUrl == url) return;
    m_wsUrl = url;
    emit wsUrlChanged();
}

void AudioStreamer::start()
{
    if (m_streaming) return;

    QAudioFormat format;
    format.setSampleRate(44100);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);

    auto devInfo = QMediaDevices::defaultAudioInput();
    if (!devInfo.isFormatSupported(format)) {
        format = devInfo.preferredFormat();
        qDebug() << "AudioStreamer: using preferred format, sampleRate=" << format.sampleRate()
                 << "channels=" << format.channelCount()
                 << "sampleFormat=" << format.sampleFormat();
    }

    m_audioSource = new QAudioSource(devInfo, format, this);
    m_audioDevice = m_audioSource->start();

    if (!m_audioDevice) {
        delete m_audioSource;
        m_audioSource = nullptr;
        emit error("无法启动麦克风，请检查权限");
        return;
    }

    connect(m_audioDevice, &QIODevice::readyRead, this, &AudioStreamer::onAudioReadyRead);

    m_webSocket = new QWebSocket();
    connect(m_webSocket, &QWebSocket::connected, this, &AudioStreamer::onWsConnected);
    connect(m_webSocket, &QWebSocket::disconnected, this, &AudioStreamer::onWsDisconnected);
    connect(m_webSocket, &QWebSocket::errorOccurred, this, &AudioStreamer::onWsError);

    m_webSocket->open(QUrl(m_wsUrl));

    m_streaming = true;
    emit streamingChanged();
}

void AudioStreamer::stop()
{
    if (m_audioSource) {
        m_audioSource->stop();
        m_audioSource->deleteLater();
        m_audioSource = nullptr;
        m_audioDevice = nullptr;
    }

    if (m_webSocket) {
        m_webSocket->close();
        m_webSocket->deleteLater();
        m_webSocket = nullptr;
    }

    if (m_streaming) {
        m_streaming = false;
        emit streamingChanged();
    }
}

void AudioStreamer::onWsConnected()
{
    qDebug() << "AudioStreamer: WebSocket connected";
}

void AudioStreamer::onWsDisconnected()
{
    qDebug() << "AudioStreamer: WebSocket disconnected";
}

void AudioStreamer::onWsError()
{
    QString err = m_webSocket ? m_webSocket->errorString() : "Unknown error";
    qDebug() << "AudioStreamer: WebSocket error:" << err;
    emit error(err);
}

void AudioStreamer::onAudioReadyRead()
{
    if (!m_alive.loadAcquire() || !m_webSocket || !m_audioDevice) return;

    if (m_webSocket->state() == QAbstractSocket::ConnectedState) {
        QByteArray data = m_audioDevice->readAll();
        if (!data.isEmpty()) {
            m_webSocket->sendBinaryMessage(data);
        }
    }
}
