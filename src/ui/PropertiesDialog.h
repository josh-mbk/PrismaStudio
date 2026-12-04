#pragma once
#include "core/Property.h"
#include <QDialog>
#include <QLineEdit>
#include <functional>

class PropertyForm;

/// Dialogue de propriétés d'une source. Les changements sont appliqués en direct
/// (aperçu immédiat) et annulés si l'utilisateur ferme avec "Annuler".
class PropertiesDialog : public QDialog {
    Q_OBJECT
public:
    using ApplyFn = std::function<void(const QString& name, const QVariantMap& values)>;
    PropertiesDialog(const QString& title, const prisma::PropertyDefs& defs, const QVariantMap& values,
                     const QString& name, ApplyFn apply, QWidget* parent = nullptr);
    void reject() override;

private:
    QLineEdit* m_name;
    PropertyForm* m_form;
    ApplyFn m_apply;
    QString m_origName;
    QVariantMap m_origValues;
};
