#pragma once
#include "core/Scene.h"
#include <QImage>
#include <QWidget>
#include <memory>

/// Aperçu du canevas avec sélection, déplacement et redimensionnement des calques à la souris.
/// Coins : redimensionnement proportionnel (Maj = libre). Bords : étirement sur un axe.
class PreviewWidget : public QWidget {
    Q_OBJECT
public:
    explicit PreviewWidget(QWidget* parent = nullptr);

    void setFrame(const QImage& img);
    void setScene(prisma::Scene* scene) { m_scene = scene; m_selected.reset(); update(); }
    void setSelected(const std::shared_ptr<prisma::SceneItem>& item) { m_selected = item; update(); }
    std::shared_ptr<prisma::SceneItem> selected() const { return m_selected; }

signals:
    void itemSelected(std::shared_ptr<prisma::SceneItem> item);
    void itemModified();

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;

private:
    enum class Mode { None, Move, Resize };

    QRectF canvasRect() const;
    double viewScale() const;
    QPointF toCanvas(const QPoint& p) const;
    QPointF toWidget(const QPointF& c) const;
    int hitHandle(const QPoint& p) const;
    std::shared_ptr<prisma::SceneItem> hitItem(const QPointF& canvasPos) const;
    bool selectedValid() const;

    QImage m_frame;
    prisma::Scene* m_scene = nullptr;
    std::shared_ptr<prisma::SceneItem> m_selected;

    Mode m_mode = Mode::None;
    QPointF m_press;
    double m_x0 = 0, m_y0 = 0, m_w0 = 0, m_h0 = 0;
    int m_sx = 0, m_sy = 0;
};
