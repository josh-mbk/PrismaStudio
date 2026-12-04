#pragma once
#include "core/Export.h"
#include "core/Source.h"
#include <QVideoFrame>
#include <QVideoSink>

namespace prisma {

/// Base des sources alimentées par un QVideoSink (caméra, capture, lecteur).
/// La conversion QVideoFrame -> QImage est faite à la demande, à la cadence du rendu,
/// pas à la cadence (parfois plus élevée) de la source.
class PRISMA_EXPORT VideoSinkSource : public Source {
    Q_OBJECT
public:
    VideoSinkSource();
    QImage frame() override;
protected:
    QVideoSink* sink() { return &m_sink; }
private:
    QVideoSink m_sink;
    QVideoFrame m_video;
    QImage m_image;
    bool m_dirty = false;
};

} // namespace prisma
