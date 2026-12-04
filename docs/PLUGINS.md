# Écrire un plugin pour Prisma Studio

Un plugin est une bibliothèque dynamique (`.so` / `.dll` / `.dylib`) qui implémente `prisma::IPrismaPlugin`.
Il peut enregistrer des **sources**, des **filtres** et ajouter des **actions de menu**.

## Où l'installer ?

Prisma Studio scanne, au démarrage :

1. `<dossier de l'application>/plugins`
2. `<dossier de données utilisateur>/PrismaStudio/plugins` (ex. `~/.local/share/PrismaStudio/plugins`)
3. les dossiers listés dans la variable d'environnement `PRISMA_PLUGIN_PATH`

Menu **Plugins > Plugins installés…** : liste des plugins chargés et des erreurs éventuelles.

## Squelette

Le plus simple : copier `plugins/example_plugin/`. Les pièces essentielles :

**plugin.json** — version d'API attendue
```json
{ "api": 1 }
```

**MonPlugin.h**
```cpp
#include "plugin/PluginInterface.h"

class MonPlugin : public QObject, public prisma::IPrismaPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID PRISMA_PLUGIN_IID FILE "plugin.json")
    Q_INTERFACES(prisma::IPrismaPlugin)
public:
    QString pluginId() const override { return "org.exemple.monplugin"; }
    QString pluginName() const override { return "Mon plugin"; }
    QString pluginVersion() const override { return "1.0.0"; }
    void registerTypes(prisma::Registry& r) override;
    void initialize(prisma::PluginHost* host) override;   // optionnel
};
```

**Nouvelle source** : dériver de `prisma::Source`
```cpp
class MaSource : public prisma::Source {
    Q_OBJECT
public:
    QString typeId() const override { return "org.exemple.ma_source"; }  // stable : sert à la sauvegarde
    QString typeName() const override { return tr("Ma source"); }
    prisma::PropertyDefs propertyDefs() const override {
        return { prisma::PropertyDef::text("label", tr("Libellé"), "Bonjour") };
    }
protected:
    void propsChanged() override {           // appelé à la création et à chaque modification
        QImage img(400, 100, QImage::Format_ARGB32_Premultiplied);
        /* ... dessiner ... */
        setFrame(img);                        // publie une nouvelle image
    }
};
```
- Pour une source animée, appelez `setFrame()` depuis un `QTimer`.
- Pour produire du son : `audioChannel()->pushRaw(data, bytes, QAudioFormat)` (n'importe quel format PCM).

**Nouveau filtre** : dériver de `prisma::Filter` et implémenter `QImage apply(const QImage&)`.

**Enregistrement**
```cpp
void MonPlugin::registerTypes(prisma::Registry& r) {
    r.registerSource("org.exemple.ma_source", tr("Ma source"), [] { return new MaSource; });
    r.registerFilter("org.exemple.mon_filtre", tr("Mon filtre"), [] { return new MonFiltre; });
}
```

## Propriétés et interface

Les propriétés sont décrites par `PropertyDef` (texte, nombre, booléen, couleur, fichier, liste, police) :
**l'interface génère le formulaire automatiquement** — un plugin n'a donc besoin d'aucun code Qt Widgets.
Les valeurs sont sauvegardées dans le projet (JSON). Les couleurs sont des chaînes `#AARRGGBB`.

## CMake

```cmake
add_library(mon_plugin MODULE MonPlugin.cpp MonPlugin.h plugin.json)
target_link_libraries(mon_plugin PRIVATE prisma_core Qt6::Core Qt6::Gui)
set_target_properties(mon_plugin PROPERTIES PREFIX "")
```

## Compatibilité

Le plugin doit être compilé avec la **même version de Qt** et la même version de `prisma_core` que l'application.
`kPluginApiVersion` (`plugin/PluginInterface.h`) est incrémentée à chaque rupture d'API ; un plugin d'une autre version est refusé avec un message explicite.
