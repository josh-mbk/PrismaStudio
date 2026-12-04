#include "core/Compositor.h"
#include <QPainter>

namespace prisma {

QImage Compositor::render(Scene* scene) const {
    QImage canvas(m_size, QImage::Format_RGBA8888_Premultiplied);
    canvas.fill(Qt::black);
    if (!scene)
        return canvas;

    QPainter p(&canvas);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.setRenderHint(QPainter::Antialiasing, true);
    for (const auto& item : std::as_const(scene->items)) {
        if (!item->visible)
            continue;
        item->ensureSized(m_size);
        const QImage img = item->image();
        if (img.isNull() || item->w <= 0 || item->h <= 0)
            continue;
        p.save();
        p.setOpacity(item->opacity);
        p.setTransform(item->toCanvas());
        p.drawImage(QRectF(-item->w / 2, -item->h / 2, item->w, item->h), img);
        p.restore();
    }
    p.end();
    return canvas;
}

} // namespace prisma
