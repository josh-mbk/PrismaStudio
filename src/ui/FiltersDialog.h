#pragma once
#include "core/SceneItem.h"
#include <QDialog>

class QListWidget;
class QVBoxLayout;
class PropertyForm;

/// Gestion de la chaîne de filtres d'un calque (ajout, ordre, activation, réglages en direct).
class FiltersDialog : public QDialog {
    Q_OBJECT
public:
    FiltersDialog(std::shared_ptr<prisma::SceneItem> item, QWidget* parent = nullptr);

private:
    void refresh(int select = -1);
    void showSelected();
    void move(int delta);

    std::shared_ptr<prisma::SceneItem> m_item;
    QListWidget* m_list;
    QVBoxLayout* m_formHost;
    PropertyForm* m_form = nullptr;
};
