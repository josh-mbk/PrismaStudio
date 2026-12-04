#include "ui/PreviewWidget.h"
#include <QMouseEvent>
#include <QPainter>
#include <QtMath>
#include <algorithm>

namespace {
constexpr int kHandles[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
constexpr double kMinSize = 8.0;
}

PreviewWidget::PreviewWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(320, 180);
    setMouseTracking(false);
}

void PreviewWidget::setFrame(const QImage& img) {
    m_frame = img;
    update();
}

QRectF PreviewWidget::canvasRect() const {
    if (m_frame.isNull())
        return {};
    const QRectF avail = QRectF(rect()).adjusted(8, 8, -8, -8);
    const double k = std::min(avail.width() / m_frame.width(), avail.height() / m_frame.height());
    const QSizeF s(m_frame.width() * k, m_frame.height() * k);
    return QRectF(avail.center().x() - s.width() / 2, avail.center().y() - s.height() / 2, s.width(), s.height());
}

double PreviewWidget::viewScale() const {
    return m_frame.isNull() ? 1.0 : canvasRect().width() / m_frame.width();
}

QPointF PreviewWidget::toCanvas(const QPoint& p) const {
    const QRectF cr = canvasRect();
    const double s = viewScale();
    return {(p.x() - cr.x()) / s, (p.y() - cr.y()) / s};
}

QPointF PreviewWidget::toWidget(const QPointF& c) const {
    const QRectF cr = canvasRect();
    const double s = viewScale();
    return {cr.x() + c.x() * s, cr.y() + c.y() * s};
}

bool PreviewWidget::selectedValid() const {
    return m_selected && m_scene && m_scene->find(m_selected->id());
}

void PreviewWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(24, 24, 28));
    if (m_frame.isNull())
        return;
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(canvasRect(), m_frame);

    if (!selectedValid())
        return;
    const auto& it = m_selected;
    const QTransform t = it->toCanvas();
    QPolygonF poly;
    for (const QPointF& c : t.map(QPolygonF(QRectF(-it->w / 2, -it->h / 2, it->w, it->h))))
        poly << toWidget(c);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(255, 60, 90), 2));
    p.setBrush(Qt::NoBrush);
    p.drawPolygon(poly);
    if (it->locked)
        return;
    p.setBrush(QColor(255, 60, 90));
    p.setPen(Qt::NoPen);
    for (const auto& h : kHandles) {
        const QPointF w = toWidget(t.map(QPointF(h[0] * it->w / 2, h[1] * it->h / 2)));
        p.drawRect(QRectF(w.x() - 4, w.y() - 4, 8, 8));
    }
}

int PreviewWidget::hitHandle(const QPoint& pos) const {
    if (!selectedValid())
        return -1;
    const QTransform t = m_selected->toCanvas();
    for (int i = 0; i < 8; ++i) {
        const QPointF w = toWidget(t.map(QPointF(kHandles[i][0] * m_selected->w / 2,
                                                 kHandles[i][1] * m_selected->h / 2)));
        if (QLineF(w, pos).length() <= 9)
            return i;
    }
    return -1;
}

std::shared_ptr<prisma::SceneItem> PreviewWidget::hitItem(const QPointF& c) const {
    if (!m_scene)
        return nullptr;
    for (int i = int(m_scene->items.size()) - 1; i >= 0; --i) {
        const auto& it = m_scene->items[i];
        if (!it->visible)
            continue;
        bool ok = false;
        const QPointF l = it->toCanvas().inverted(&ok).map(c);
        if (ok && std::abs(l.x()) <= it->w / 2 && std::abs(l.y()) <= it->h / 2)
            return it;
    }
    return nullptr;
}

void PreviewWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || m_frame.isNull())
        return;
    const QPointF c = toCanvas(e->pos());

    const int h = hitHandle(e->pos());
    if (h >= 0 && !m_selected->locked) {
        m_mode = Mode::Resize;
        m_sx = kHandles[h][0];
        m_sy = kHandles[h][1];
        m_press = c;
        m_x0 = m_selected->x; m_y0 = m_selected->y;
        m_w0 = m_selected->w; m_h0 = m_selected->h;
        return;
    }
    auto it = hitItem(c);
    if (it != m_selected) {
        m_selected = it;
        emit itemSelected(it);
    }
    if (it && !it->locked) {
        m_mode = Mode::Move;
        m_press = c;
        m_x0 = it->x;
        m_y0 = it->y;
    }
    update();
}

void PreviewWidget::mouseMoveEvent(QMouseEvent* e) {
    if (m_mode == Mode::None || !selectedValid())
        return;
    const QPointF pos = toCanvas(e->pos());
    auto& it = m_selected;

    if (m_mode == Mode::Move) {
        it->x = m_x0 + (pos.x() - m_press.x());
        it->y = m_y0 + (pos.y() - m_press.y());
    } else {
        // Redimensionnement dans le repère local (tient compte de la rotation) ; le point
        // opposé à la poignée reste fixe.
        const double th = qDegreesToRadians(it->rotation);
        const QPointF u(std::cos(th), std::sin(th)), v(-std::sin(th), std::cos(th));
        const QPointF c0(m_x0 + m_w0 / 2, m_y0 + m_h0 / 2);
        const QPointF d = pos - c0;
        const double lx = d.x() * u.x() + d.y() * u.y();
        const double ly = d.x() * v.x() + d.y() * v.y();

        double nw = m_w0, nh = m_h0;
        if (m_sx) nw = m_sx * lx + m_w0 / 2;
        if (m_sy) nh = m_sy * ly + m_h0 / 2;
        const bool corner = m_sx && m_sy;
        if (corner && !(e->modifiers() & Qt::ShiftModifier)) {
            const double k = std::max(nw / m_w0, nh / m_h0);
            nw = m_w0 * k;
            nh = m_h0 * k;
        }
        nw = std::max(kMinSize, nw);
        nh = std::max(kMinSize, nh);

        const QPointF anchor = c0 + u * (-m_sx * m_w0 / 2) + v * (-m_sy * m_h0 / 2);
        const QPointF c1 = anchor - (u * (-m_sx * nw / 2) + v * (-m_sy * nh / 2));
        it->w = nw;
        it->h = nh;
        it->x = c1.x() - nw / 2;
        it->y = c1.y() - nh / 2;
    }
    update();
}

void PreviewWidget::mouseReleaseEvent(QMouseEvent*) {
    if (m_mode != Mode::None)
        emit itemModified();
    m_mode = Mode::None;
}
