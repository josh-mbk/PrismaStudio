#pragma once
#include "core/Export.h"
#include "core/Scene.h"
#include <QImage>
#include <QSize>

namespace prisma {

/// Compose une scène en une image du canevas (RGBA8888, opaque).
/// Rendu CPU (QPainter) : simple et portable. Le même QImage alimente l'aperçu et l'encodeur.
class PRISMA_EXPORT Compositor {
public:
    explicit Compositor(QSize size = {1920, 1080}) : m_size(size) {}
    void setSize(QSize size) { m_size = size; }
    QSize size() const { return m_size; }
    QImage render(Scene* scene) const;

private:
    QSize m_size;
};

} // namespace prisma
