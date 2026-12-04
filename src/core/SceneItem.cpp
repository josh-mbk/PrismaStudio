#include "core/SceneItem.h"
#include "core/Registry.h"
#include <QJsonArray>
#include <QUuid>
#include <algorithm>

namespace prisma {

SceneItem::SceneItem(std::shared_ptr<Source> source)
    : m_id(QUuid::createUuid().toString(QUuid::WithoutBraces)), m_source(std::move(source)) {}

QImage SceneItem::image() {
    const QImage src = m_source->frame();
    if (src.isNull())
        return {};
    quint64 sig = m_source->frameId() + 0x9e3779b97f4a7c15ULL;
    for (const auto& f : std::as_const(m_filters))
        sig = (sig ^ (f->revision() * 2 + (f->enabled() ? 1 : 0))) * 1099511628211ULL;
    if (sig == m_cacheSig && !m_cache.isNull())
        return m_cache;
    QImage img = src;
    for (const auto& f : std::as_const(m_filters))
        if (f->enabled())
            img = f->apply(img);
    m_cache = img;
    m_cacheSig = sig;
    return img;
}

void SceneItem::ensureSized(const QSize& canvas) {
    if (sized)
        return;
    const QImage img = image();
    if (img.isNull())
        return;
    const double sw = img.width(), sh = img.height();
    const double k = std::min({1.0, canvas.width() / sw, canvas.height() / sh});
    w = sw * k;
    h = sh * k;
    x = (canvas.width() - w) / 2;
    y = (canvas.height() - h) / 2;
    sized = true;
}

void SceneItem::fitToCanvas(const QSize& canvas) {
    const QImage img = image();
    if (img.isNull())
        return;
    const double k = std::min(double(canvas.width()) / img.width(), double(canvas.height()) / img.height());
    w = img.width() * k;
    h = img.height() * k;
    rotation = 0;
    centerOn(canvas);
    sized = true;
}

void SceneItem::stretchToCanvas(const QSize& canvas) {
    x = y = 0;
    w = canvas.width();
    h = canvas.height();
    rotation = 0;
    sized = true;
}

void SceneItem::centerOn(const QSize& canvas) {
    x = (canvas.width() - w) / 2;
    y = (canvas.height() - h) / 2;
}

void SceneItem::resetSize() {
    const QImage img = image();
    if (img.isNull())
        return;
    const QPointF c = center();
    w = img.width();
    h = img.height();
    x = c.x() - w / 2;
    y = c.y() - h / 2;
    sized = true;
}

QTransform SceneItem::toCanvas() const {
    QTransform t;
    const QPointF c = center();
    t.translate(c.x(), c.y());
    t.rotate(rotation);
    return t;
}

QJsonObject SceneItem::toJson() const {
    QJsonObject o;
    o["id"] = m_id;
    o["visible"] = visible;
    o["locked"] = locked;
    o["sized"] = sized;
    o["x"] = x; o["y"] = y; o["w"] = w; o["h"] = h;
    o["rotation"] = rotation;
    o["opacity"] = opacity;
    QJsonObject src;
    src["type"] = m_source->typeId();
    src["id"] = m_source->id();
    src["name"] = m_source->name();
    src["props"] = QJsonObject::fromVariantMap(m_source->props());
    o["source"] = src;
    QJsonArray filters;
    for (const auto& f : m_filters) {
        QJsonObject fo;
        fo["type"] = f->typeId();
        fo["enabled"] = f->enabled();
        fo["props"] = QJsonObject::fromVariantMap(f->props());
        filters.append(fo);
    }
    o["filters"] = filters;
    return o;
}

std::shared_ptr<SceneItem> SceneItem::fromJson(const QJsonObject& o) {
    const QJsonObject s = o["source"].toObject();
    auto source = Registry::instance().createSource(s["type"].toString(),
                                                    s["props"].toObject().toVariantMap(),
                                                    s["name"].toString());
    if (!source)
        return nullptr; // type inconnu (plugin manquant) : l'élément est ignoré
    source->setId(s["id"].toString(source->id()));
    auto item = std::make_shared<SceneItem>(source);
    item->m_id = o["id"].toString(item->m_id);
    item->visible = o["visible"].toBool(true);
    item->locked = o["locked"].toBool(false);
    item->sized = o["sized"].toBool(false);
    item->x = o["x"].toDouble(); item->y = o["y"].toDouble();
    item->w = o["w"].toDouble(); item->h = o["h"].toDouble();
    item->rotation = o["rotation"].toDouble();
    item->opacity = o["opacity"].toDouble(1.0);
    for (const QJsonValue& v : o["filters"].toArray()) {
        const QJsonObject fo = v.toObject();
        if (auto f = Registry::instance().createFilter(fo["type"].toString(),
                                                       fo["props"].toObject().toVariantMap())) {
            f->setEnabled(fo["enabled"].toBool(true));
            item->m_filters.append(f);
        }
    }
    return item;
}

} // namespace prisma
