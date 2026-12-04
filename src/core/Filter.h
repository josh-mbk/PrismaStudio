#pragma once
#include "core/Export.h"
#include "core/Property.h"
#include <QImage>
#include <QObject>
#include <QVariantMap>

namespace prisma {

/// Filtre vidéo appliqué à l'image d'une source (couleur, fond vert, recadrage...).
class PRISMA_EXPORT Filter : public QObject {
    Q_OBJECT
public:
    explicit Filter(QObject* parent = nullptr) : QObject(parent) {}

    virtual QString typeId() const = 0;
    virtual QString typeName() const = 0;
    virtual PropertyDefs propertyDefs() const { return {}; }
    /// Transforme l'image d'entrée. Doit retourner l'entrée telle quelle si rien à faire.
    virtual QImage apply(const QImage& input) = 0;

    QVariantMap props() const { return m_props; }
    QVariant prop(const QString& key) const { return m_props.value(key); }
    void setProps(const QVariantMap& values) {
        for (auto it = values.begin(); it != values.end(); ++it)
            m_props[it.key()] = it.value();
        for (const PropertyDef& def : propertyDefs())
            if (!m_props.contains(def.key))
                m_props[def.key] = def.defaultValue;
        ++m_revision;
    }

    bool enabled() const { return m_enabled; }
    void setEnabled(bool on) { m_enabled = on; ++m_revision; }
    /// Change à chaque modification : sert d'invalidation de cache.
    quint64 revision() const { return m_revision; }

private:
    QVariantMap m_props;
    bool m_enabled = true;
    quint64 m_revision = 1;
};

} // namespace prisma
