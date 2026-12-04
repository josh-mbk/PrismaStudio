#include "sources/VideoSinkSource.h"

namespace prisma {

VideoSinkSource::VideoSinkSource() {
    connect(&m_sink, &QVideoSink::videoFrameChanged, this, [this](const QVideoFrame& f) {
        m_video = f;
        m_dirty = true;
        bumpFrameId();
    });
}

QImage VideoSinkSource::frame() {
    if (m_dirty) {
        m_dirty = false;
        if (m_video.isValid()) {
            const QImage img = m_video.toImage();
            if (!img.isNull())
                m_image = img;
        }
    }
    return m_image;
}

} // namespace prisma
