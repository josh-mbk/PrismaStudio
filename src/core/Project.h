#pragma once
#include "core/Export.h"
#include "core/Scene.h"
#include <QString>

namespace prisma {

class AudioMixer;

/// Collection de scènes + scène active. Sérialisable en JSON.
class PRISMA_EXPORT Project {
public:
    Project() { reset(); }

    void reset();
    Scene* currentScene() const;
    QList<std::shared_ptr<Scene>> scenes;
    int current = 0;

    bool save(const QString& path, const AudioMixer* mixer, QString* error = nullptr) const;
    bool load(const QString& path, AudioMixer* mixer, QString* error = nullptr);

    QJsonObject toJson(const AudioMixer* mixer) const;
    bool fromJson(const QJsonObject& json, AudioMixer* mixer);
};

} // namespace prisma
