#pragma once
#include "core/Export.h"
#include "plugin/PluginInterface.h"
#include <QPluginLoader>
#include <QStringList>
#include <memory>
#include <vector>

namespace prisma {

/// Découvre et charge les plugins (QPluginLoader).
/// Dossiers scannés : <application>/plugins, <données utilisateur>/plugins, et $PRISMA_PLUGIN_PATH.
class PRISMA_EXPORT PluginManager {
public:
    struct Info {
        QString file, id, name, version;
        bool loaded = false;
        QString error;
    };

    explicit PluginManager(PluginHost* host) : m_host(host) {}
    ~PluginManager();

    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;

    static QStringList defaultDirs();
    void loadAll(const QStringList& dirs = defaultDirs());
    const QList<Info>& plugins() const { return m_infos; }

private:
    PluginHost* m_host;
    std::vector<std::unique_ptr<QPluginLoader>> m_loaders;
    std::vector<IPrismaPlugin*> m_plugins;
    QList<Info> m_infos;
};

} // namespace prisma
