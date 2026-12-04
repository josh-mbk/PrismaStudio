#include "ui/FiltersDialog.h"
#include "core/Registry.h"
#include "ui/PropertyForm.h"
#include <QHBoxLayout>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QVBoxLayout>

FiltersDialog::FiltersDialog(std::shared_ptr<prisma::SceneItem> item, QWidget* parent)
    : QDialog(parent), m_item(std::move(item)) {
    setWindowTitle(tr("Filtres — %1").arg(m_item->source()->name()));
    resize(640, 380);
    auto* root = new QHBoxLayout(this);

    auto* left = new QVBoxLayout;
    m_list = new QListWidget;
    left->addWidget(m_list, 1);
    auto* buttons = new QHBoxLayout;
    auto* add = new QPushButton("+");
    auto* del = new QPushButton("−");
    auto* up = new QPushButton("▲");
    auto* down = new QPushButton("▼");
    for (auto* b : {add, del, up, down}) {
        b->setFixedWidth(34);
        buttons->addWidget(b);
    }
    buttons->addStretch();
    left->addLayout(buttons);
    root->addLayout(left, 1);

    auto* right = new QWidget;
    m_formHost = new QVBoxLayout(right);
    m_formHost->setContentsMargins(0, 0, 0, 0);
    m_formHost->addStretch();
    root->addWidget(right, 2);

    connect(add, &QPushButton::clicked, this, [this, add] {
        QMenu menu;
        for (const auto& t : prisma::Registry::instance().filterTypes()) {
            const QString id = t.id;
            menu.addAction(t.name, [this, id] {
                if (auto f = prisma::Registry::instance().createFilter(id)) {
                    m_item->filters().append(f);
                    refresh(int(m_item->filters().size()) - 1);
                }
            });
        }
        menu.exec(add->mapToGlobal(QPoint(0, add->height())));
    });
    connect(del, &QPushButton::clicked, this, [this] {
        const int r = m_list->currentRow();
        if (r >= 0) {
            m_item->filters().removeAt(r);
            refresh(qMin(r, int(m_item->filters().size()) - 1));
        }
    });
    connect(up, &QPushButton::clicked, this, [this] { move(-1); });
    connect(down, &QPushButton::clicked, this, [this] { move(+1); });
    connect(m_list, &QListWidget::currentRowChanged, this, [this] { showSelected(); });
    connect(m_list, &QListWidget::itemChanged, this, [this](QListWidgetItem* li) {
        const int r = m_list->row(li);
        if (r >= 0 && r < m_item->filters().size())
            m_item->filters()[r]->setEnabled(li->checkState() == Qt::Checked);
    });
    refresh(m_item->filters().isEmpty() ? -1 : 0);
}

void FiltersDialog::refresh(int select) {
    m_list->blockSignals(true);
    m_list->clear();
    for (const auto& f : m_item->filters()) {
        auto* li = new QListWidgetItem(f->typeName(), m_list);
        li->setFlags(li->flags() | Qt::ItemIsUserCheckable);
        li->setCheckState(f->enabled() ? Qt::Checked : Qt::Unchecked);
    }
    m_list->blockSignals(false);
    m_list->setCurrentRow(select);
    showSelected();
}

void FiltersDialog::move(int delta) {
    const int r = m_list->currentRow(), n = r + delta;
    if (r < 0 || n < 0 || n >= m_item->filters().size())
        return;
    m_item->filters().swapItemsAt(r, n);
    m_item->filters()[r]->setEnabled(m_item->filters()[r]->enabled());   // invalide le cache
    refresh(n);
}

void FiltersDialog::showSelected() {
    delete m_form;
    m_form = nullptr;
    const int r = m_list->currentRow();
    if (r < 0 || r >= m_item->filters().size())
        return;
    auto filter = m_item->filters()[r];
    m_form = new PropertyForm(filter->propertyDefs(), filter->props(), this);
    connect(m_form, &PropertyForm::edited, this, [this, filter] { filter->setProps(m_form->values()); });
    m_formHost->insertWidget(0, m_form);
}
