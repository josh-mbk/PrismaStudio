#pragma once
#include "plugin/PluginInterface.h"
#include <QObject>

/// Plugin d'exemple : ajoute une source "Horloge", un filtre "Inversion des couleurs"
/// et une entrée de menu.
class ExamplePlugin : public QObject, public prisma::IPrismaPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID PRISMA_PLUGIN_IID FILE "plugin.json")
    Q_INTERFACES(prisma::IPrismaPlugin)
public:
    QString pluginId() const override { return "org.prismastudio.example"; }
    QString pluginName() const override { return tr("Plugin d'exemple (Horloge, Inversion)"); }
    QString pluginVersion() const override { return "1.0.0"; }
    void registerTypes(prisma::Registry& registry) override;
    void initialize(prisma::PluginHost* host) override;
};
