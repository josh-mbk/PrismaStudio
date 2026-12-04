#pragma once
#include "core/Export.h"
#include "core/Filter.h"
#include "core/Source.h"
#include <QList>
#include <functional>
#include <memory>

namespace prisma {

/// Registre des types de sources et de filtres. Les types intégrés et ceux des plugins
/// s'enregistrent exactement de la même manière.
class PRISMA_EXPORT Registry {
public:
    struct SourceType { QString id, name; std::function<Source*()> create; };
    struct FilterType { QString id, name; std::function<Filter*()> create; };

    static Registry& instance();

    void registerSource(const QString& id, const QString& name, std::function<Source*()> factory);
    void registerFilter(const QString& id, const QString& name, std::function<Filter*()> factory);

    QList<SourceType> sourceTypes() const { return m_sources; }
    QList<FilterType> filterTypes() const { return m_filters; }

    /// Retourne nullptr si le type est inconnu (ex. plugin absent).
    std::shared_ptr<Source> createSource(const QString& typeId, const QVariantMap& props = {},
                                         const QString& name = {}) const;
    std::shared_ptr<Filter> createFilter(const QString& typeId, const QVariantMap& props = {}) const;

private:
    QList<SourceType> m_sources;
    QList<FilterType> m_filters;
};

/// Enregistre toutes les sources/filtres intégrés (appelé une fois au démarrage).
PRISMA_EXPORT void registerBuiltinTypes(Registry& registry);

} // namespace prisma
