#pragma once
#include "core/Export.h"
#include "core/SceneItem.h"
#include <QJsonObject>
#include <memory>

namespace prisma {

/// Une scène : une pile de calques. items[0] est le calque du fond, le dernier est au-dessus.
class PRISMA_EXPORT Scene {
public:
    explicit Scene(QString name = {}) : name(std::move(name)) {}

    std::shared_ptr<SceneItem> find(const QString& id) const;
    void add(std::shared_ptr<SceneItem> item) { items.append(std::move(item)); }
    void remove(const QString& id);
    void moveUp(const QString& id);   ///< vers l'avant-plan
    void moveDown(const QString& id); ///< vers l'arrière-plan

    QJsonObject toJson() const;
    static std::shared_ptr<Scene> fromJson(const QJsonObject& json);

    QString name;
    QList<std::shared_ptr<SceneItem>> items;
};

} // namespace prisma
