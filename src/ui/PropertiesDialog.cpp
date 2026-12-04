#include "ui/PropertiesDialog.h"
#include "ui/PropertyForm.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

PropertiesDialog::PropertiesDialog(const QString& title, const prisma::PropertyDefs& defs,
                                   const QVariantMap& values, const QString& name, ApplyFn apply,
                                   QWidget* parent)
    : QDialog(parent), m_apply(std::move(apply)), m_origName(name), m_origValues(values) {
    setWindowTitle(title);
    setMinimumWidth(420);
    auto* lay = new QVBoxLayout(this);
    auto* top = new QFormLayout;
    m_name = new QLineEdit(name);
    top->addRow(tr("Nom"), m_name);
    lay->addLayout(top);
    m_form = new PropertyForm(defs, values, this);
    lay->addWidget(m_form);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    lay->addWidget(box);
    connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto apply_now = [this] { m_apply(m_name->text().trimmed(), m_form->values()); };
    connect(m_form, &PropertyForm::edited, this, apply_now);
    connect(m_name, &QLineEdit::textChanged, this, apply_now);
}

void PropertiesDialog::reject() {
    m_apply(m_origName, m_origValues);   // annule les modifications appliquées en direct
    QDialog::reject();
}
