#include "src/mjpegvideoitem.h"
#include "src/mjpegstreamer.h"
#include <QPainter>

MjpegVideoItem::MjpegVideoItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
}

void MjpegVideoItem::paint(QPainter *painter)
{
    if (m_frame.isNull()) {
        painter->fillRect(boundingRect(), QColor("#070b14"));
        return;
    }

    QSizeF scaled = m_frame.size();
    scaled.scale(boundingRect().size(), Qt::KeepAspectRatio);

    qreal x = (boundingRect().width() - scaled.width()) / 2.0;
    qreal y = (boundingRect().height() - scaled.height()) / 2.0;

    QRectF target(x, y, scaled.width(), scaled.height());
    painter->drawImage(target, m_frame);
}

void MjpegVideoItem::setStreamer(MjpegStreamer *streamer)
{
    if (m_streamer == streamer) return;

    if (m_streamer)
        disconnect(m_streamer, nullptr, this, nullptr);

    m_streamer = streamer;

    if (m_streamer) {
        connect(m_streamer, &MjpegStreamer::frameReady, this, &MjpegVideoItem::onFrameReady);
    }

    emit streamerChanged();
}

void MjpegVideoItem::onFrameReady()
{
    if (!m_streamer) return;
    m_frame = m_streamer->lastFrame();
    update();
}
