#include "ui/PropertyForm.h"
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFontComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>

using prisma::PropertyDef;

static void paintColorButton(QPushButton* b, const QColor& c) {
    b->setProperty("color", c.name(QColor::HexArgb));
    b->setText(c.name(QColor::HexArgb));
    b->setStyleSheet(QString("background-color: rgba(%1,%2,%3,%4); color: %5;")
                         .arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha())
                         .arg(c.lightness() > 128 || c.alpha() < 128 ? "black" : "white"));
}

PropertyForm::PropertyForm(const prisma::PropertyDefs& defs, const QVariantMap& values, QWidget* parent)
    : QWidget(parent) {
    auto* form = new QFormLayout(this);
    form->setContentsMargins(0, 0, 0, 0);

    for (const PropertyDef& d : defs) {
        const QVariant v = values.contains(d.key) ? values.value(d.key) : d.defaultValue;
        Field f;
        f.def = d;
        switch (d.type) {
        case PropertyDef::Type::Text: {
            auto* w = new QLineEdit(v.toString());
            connect(w, &QLineEdit::textChanged, this, &PropertyForm::edited);
            f.widget = w;
            break;
        }
        case PropertyDef::Type::MultilineText: {
            auto* w = new QPlainTextEdit(v.toString());
            w->setMaximumHeight(90);
            connect(w, &QPlainTextEdit::textChanged, this, &PropertyForm::edited);
            f.widget = w;
            break;
        }
        case PropertyDef::Type::Int: {
            auto* w = new QSpinBox;
            w->setRange(int(d.min), int(d.max));
            w->setValue(v.toInt());
            connect(w, &QSpinBox::valueChanged, this, &PropertyForm::edited);
            f.widget = w;
            break;
        }
        case PropertyDef::Type::Double: {
            auto* w = new QDoubleSpinBox;
            w->setRange(d.min, d.max);
            w->setSingleStep(d.step);
            w->setDecimals(2);
            w->setValue(v.toDouble());
            connect(w, &QDoubleSpinBox::valueChanged, this, &PropertyForm::edited);
            f.widget = w;
            break;
        }
        case PropertyDef::Type::Bool: {
            auto* w = new QCheckBox;
            w->setChecked(v.toBool());
            connect(w, &QCheckBox::toggled, this, &PropertyForm::edited);
            f.widget = w;
            break;
        }
        case PropertyDef::Type::Color: {
            auto* w = new QPushButton;
            paintColorButton(w, QColor(v.toString()));
            connect(w, &QPushButton::clicked, this, [this, w] {
                const QColor c = QColorDialog::getColor(QColor(w->property("color").toString()), this,
                                                        tr("Choisir une couleur"),
                                                        QColorDialog::ShowAlphaChannel);
                if (c.isValid()) {
                    paintColorButton(w, c);
                    emit edited();
                }
            });
            f.widget = w;
            break;
        }
        case PropertyDef::Type::File: {
            auto* box = new QWidget;
            auto* lay = new QHBoxLayout(box);
            lay->setContentsMargins(0, 0, 0, 0);
            auto* edit = new QLineEdit(v.toString());
            auto* btn = new QPushButton("…");
            btn->setFixedWidth(32);
            lay->addWidget(edit, 1);
            lay->addWidget(btn);
            connect(edit, &QLineEdit::textChanged, this, &PropertyForm::edited);
            const QString filter = d.fileFilter;
            connect(btn, &QPushButton::clicked, this, [this, edit, filter] {
                const QString p = QFileDialog::getOpenFileName(this, tr("Choisir un fichier"), edit->text(), filter);
                if (!p.isEmpty())
                    edit->setText(p);
            });
            f.widget = box;
            f.fileEdit = edit;
            break;
        }
        case PropertyDef::Type::Choice: {
            auto* w = new QComboBox;
            int sel = 0;
            for (int i = 0; i < d.choices.size(); ++i) {
                w->addItem(d.choices[i].first, d.choices[i].second);
                if (d.choices[i].second.toString() == v.toString())
                    sel = i;
            }
            w->setCurrentIndex(sel);
            connect(w, &QComboBox::currentIndexChanged, this, &PropertyForm::edited);
            f.widget = w;
            break;
        }
        case PropertyDef::Type::Font: {
            auto* w = new QFontComboBox;
            w->setCurrentFont(QFont(v.toString()));
            connect(w, &QFontComboBox::currentFontChanged, this, &PropertyForm::edited);
            f.widget = w;
            break;
        }
        }
        form->addRow(d.label, f.widget);
        m_fields.append(f);
    }
}

QVariantMap PropertyForm::values() const {
    QVariantMap m;
    for (const Field& f : m_fields) {
        QVariant v;
        switch (f.def.type) {
        case PropertyDef::Type::Text: v = static_cast<QLineEdit*>(f.widget)->text(); break;
        case PropertyDef::Type::MultilineText: v = static_cast<QPlainTextEdit*>(f.widget)->toPlainText(); break;
        case PropertyDef::Type::Int: v = static_cast<QSpinBox*>(f.widget)->value(); break;
        case PropertyDef::Type::Double: v = static_cast<QDoubleSpinBox*>(f.widget)->value(); break;
        case PropertyDef::Type::Bool: v = static_cast<QCheckBox*>(f.widget)->isChecked(); break;
        case PropertyDef::Type::Color: v = f.widget->property("color").toString(); break;
        case PropertyDef::Type::File: v = f.fileEdit->text(); break;
        case PropertyDef::Type::Choice: v = static_cast<QComboBox*>(f.widget)->currentData(); break;
        case PropertyDef::Type::Font: v = static_cast<QFontComboBox*>(f.widget)->currentFont().family(); break;
        }
        m[f.def.key] = v;
    }
    return m;
}
