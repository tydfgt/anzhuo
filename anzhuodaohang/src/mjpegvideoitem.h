#ifndef MJPEGVIDEOITEM_H
#define MJPEGVIDEOITEM_H

#include <QQuickPaintedItem>
#include <QImage>
#include "src/mjpegstreamer.h"

class MjpegVideoItem : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(MjpegStreamer *streamer READ streamer WRITE setStreamer NOTIFY streamerChanged)

public:
    explicit MjpegVideoItem(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    MjpegStreamer *streamer() const { return m_streamer; }
    void setStreamer(MjpegStreamer *streamer);

signals:
    void streamerChanged();

private slots:
    void onFrameReady();

private:
    MjpegStreamer *m_streamer = nullptr;
    QImage m_frame;
};

#endif
