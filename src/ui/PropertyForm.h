#pragma once
#include "core/Property.h"
#include <QLineEdit>
#include <QVariantMap>
#include <QWidget>

/// Formulaire généré à partir d'une liste de PropertyDef (sources, filtres, plugins).
class PropertyForm : public QWidget {
    Q_OBJECT
public:
    PropertyForm(const prisma::PropertyDefs& defs, const QVariantMap& values, QWidget* parent = nullptr);
    QVariantMap values() const;

signals:
    void edited();

private:
    struct Field {
        prisma::PropertyDef def;
        QWidget* widget = nullptr;
        QLineEdit* fileEdit = nullptr;
    };
    QList<Field> m_fields;
};
