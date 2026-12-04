#pragma once
#include "core/Registry.h"
#include <QObject>
#include <QString>
#include <functional>

namespace prisma {

/// Version de l'API de plugins. À incrémenter en cas de rupture de compatibilité.
constexpr int kPluginApiVersion = 1;

/// Services de l'application mis à disposition des plugins.
class PluginHost {
public:
    virtual ~PluginHost() = default;
    /// Ajoute une entrée dans le menu "Plugins > <menu>".
    virtual void addMenuAction(const QString& menu, const QString& text, std::function<void()> callback) = 0;
    virtual void showMessage(const QString& title, const QString& text) = 0;
};

/// Interface à implémenter par un plugin. Un plugin est une bibliothèque dynamique (.so/.dll/.dylib)
/// placée dans le dossier "plugins" ; il peut enregistrer de nouvelles sources, de nouveaux filtres
/// et ajouter des actions de menu.
class IPrismaPlugin {
public:
    virtual ~IPrismaPlugin() = default;
    virtual QString pluginId() const = 0;      ///< ex. "org.exemple.horloge"
    virtual QString pluginName() const = 0;
    virtual QString pluginVersion() const = 0;
    /// Appelé au chargement : enregistrer ici les sources et filtres.
    virtual void registerTypes(Registry& registry) = 0;
    /// Appelé ensuite : permet d'ajouter des menus, etc.
    virtual void initialize(PluginHost* host) { Q_UNUSED(host) }
    virtual void shutdown() {}
};

} // namespace prisma

#define PRISMA_PLUGIN_IID "org.prismastudio.Plugin/1"
Q_DECLARE_INTERFACE(prisma::IPrismaPlugin, PRISMA_PLUGIN_IID)
