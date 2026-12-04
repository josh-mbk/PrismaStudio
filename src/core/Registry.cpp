#include "core/Registry.h"

namespace prisma {

Registry& Registry::instance() {
    static Registry registry;
    return registry;
}

void Registry::registerSource(const QString& id, const QString& name,
                              std::function<Source*()> factory) {
    for (const auto& t : std::as_const(m_sources))
        if (t.id == id)
            return; // déjà enregistré
    m_sources.append({id, name, std::move(factory)});
}

void Registry::registerFilter(const QString& id, const QString& name,
                              std::function<Filter*()> factory) {
    for (const auto& t : std::as_const(m_filters))
        if (t.id == id)
            return;
    m_filters.append({id, name, std::move(factory)});
}

std::shared_ptr<Source> Registry::createSource(const QString& typeId, const QVariantMap& props,
                                               const QString& name) const {
    for (const auto& t : m_sources) {
        if (t.id != typeId)
            continue;
        std::shared_ptr<Source> source(t.create());
        source->setName(name.isEmpty() ? t.name : name);
        source->setProps(props);
        return source;
    }
    return nullptr;
}

std::shared_ptr<Filter> Registry::createFilter(const QString& typeId, const QVariantMap& props) const {
    for (const auto& t : m_filters) {
        if (t.id != typeId)
            continue;
        std::shared_ptr<Filter> filter(t.create());
        filter->setProps(props);
        return filter;
    }
    return nullptr;
}

} // namespace prisma
