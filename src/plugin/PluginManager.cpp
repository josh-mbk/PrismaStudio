#include "plugin/PluginManager.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonObject>
#include <QLibrary>
#include <QStandardPaths>

namespace prisma {

QStringList PluginManager::defaultDirs() {
    QStringList dirs{QCoreApplication::applicationDirPath() + "/plugins",
                     QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/plugins"};
    const QString env = qEnvironmentVariable("PRISMA_PLUGIN_PATH");
    if (!env.isEmpty())
        dirs += env.split(QDir::listSeparator(), Qt::SkipEmptyParts);
    return dirs;
}

void PluginManager::loadAll(const QStringList& dirs) {
    for (const QString& dirPath : dirs) {
        const QDir dir(dirPath);
        for (const QString& file : dir.entryList(QDir::Files)) {
            const QString path = dir.absoluteFilePath(file);
            if (!QLibrary::isLibrary(path))
                continue;

            Info info;
            info.file = path;
            auto loader = std::make_unique<QPluginLoader>(path);
            const QJsonObject meta = loader->metaData().value("MetaData").toObject();
            if (meta.value("api").toInt() != kPluginApiVersion) {
                info.error = QObject::tr("API incompatible (attendue : %1)").arg(kPluginApiVersion);
            } else if (QObject* obj = loader->instance()) {
                if (auto* plugin = qobject_cast<IPrismaPlugin*>(obj)) {
                    info.id = plugin->pluginId();
                    info.name = plugin->pluginName();
                    info.version = plugin->pluginVersion();
                    plugin->registerTypes(Registry::instance());
                    plugin->initialize(m_host);
                    m_plugins.push_back(plugin);
                    info.loaded = true;
                } else {
                    info.error = QObject::tr("Interface IPrismaPlugin introuvable");
                }
            } else {
                info.error = loader->errorString();
            }
            if (info.loaded)
                m_loaders.push_back(std::move(loader));
            else if (info.name.isEmpty())
                info.name = QFileInfo(path).fileName();
            m_infos.append(info);
        }
    }
}

PluginManager::~PluginManager() {
    for (IPrismaPlugin* p : m_plugins)
        p->shutdown();
    // Les bibliothèques ne sont volontairement pas déchargées : des sources créées par un
    // plugin peuvent encore exister pendant la fermeture de l'application.
    for (auto& l : m_loaders)
        l.release();
}

} // namespace prisma
