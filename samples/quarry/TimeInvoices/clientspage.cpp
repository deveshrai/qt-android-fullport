// Clients and their projects. A client who's been invoiced is archived instead of deleted,
// so their invoices stay.
#include "pages.h"

#include "dialogs.h"
#include "money.h"
#include "store.h"
#include "widgets.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

ClientsPage::ClientsPage(QWidget *parent)
    : QWidget(parent)
{
    const int e = em(this);
    auto col = new QVBoxLayout(this);
    col->setContentsMargins(e, e, e, e);
    col->setSpacing(e * 0.7);
    col->addWidget(pageTitle(tr("Clients")));
    auto buttons = new QHBoxLayout;
    auto newClient = new QPushButton(tr("New client"));
    newClient->setObjectName(QStringLiteral("primary"));
    auto newProject = new QPushButton(tr("New project"));
    auto remove = new QPushButton(tr("Delete"));
    remove->setObjectName(QStringLiteral("danger"));
    m_archived = new QCheckBox(tr("Archived"));
    buttons->addWidget(newClient);
    buttons->addWidget(newProject);
    buttons->addWidget(remove);
    buttons->addStretch();
    buttons->addWidget(m_archived);
    col->addLayout(buttons);
    auto hint = new QLabel(tr("Tap a client or project to edit it."));
    hint->setObjectName(QStringLiteral("muted"));
    col->addWidget(hint);

    m_tree = new QTreeWidget;
    m_tree->setColumnCount(2);
    m_tree->setHeaderHidden(true);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tree->setIndentation(e * 1.2);
    m_tree->setItemsExpandable(false);
    touchScroll(m_tree);
    m_tree->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    col->addWidget(m_tree, 1);

    connect(newClient, &QPushButton::clicked, this, [this] {
        ClientDialog dialog(Client{}, this);
        if (dialog.exec() == QDialog::Accepted) {
            Store::saveClient(dialog.client());
            emit changed();
        }
    });
    connect(newProject, &QPushButton::clicked, this, [this] {
        Project p;
        if (QTreeWidgetItem *item = m_tree->currentItem())
            p.clientId = item->parent() ? item->parent()->data(0, Qt::UserRole).toLongLong() : item->data(0, Qt::UserRole).toLongLong();
        p.color = Store::colors.at(Store::projects(0, true).size() % Store::colors.size());
        ProjectDialog dialog(p, this);
        if (dialog.exec() == QDialog::Accepted) {
            Store::saveProject(dialog.project());
            emit changed();
        }
    });
    connect(remove, &QPushButton::clicked, this, &ClientsPage::remove);
    connect(m_archived, &QCheckBox::toggled, this, &ClientsPage::refresh);
    connect(m_tree, &QTreeWidget::itemClicked, this, &ClientsPage::edit);
}

void ClientsPage::refresh()
{
    const qint64 current = m_tree->currentItem() ? m_tree->currentItem()->data(0, Qt::UserRole + 1).toLongLong() : 0;
    m_tree->clear();
    const int e = em(this);
    for (const Client &c : Store::clients(m_archived->isChecked())) {
        auto top = new QTreeWidgetItem(m_tree, {c.name + (c.archived ? tr(" (archived)") : QString()) + QLatin1Char('\n') +
                                                    (c.contact.isEmpty() ? c.email : c.contact + QStringLiteral(" · ") + c.email),
                                                tr("%1/h · %2 days").arg(Money::format(c.rate, c.currency)).arg(c.terms)});
        top->setData(0, Qt::UserRole, c.id);
        top->setData(0, Qt::UserRole + 1, c.id);
        QFont f = top->font(0);
        f.setBold(true);
        top->setFont(0, f);
        QPixmap dot(e * 0.7, e * 0.7);
        dot.fill(QColor(c.color));
        top->setIcon(0, QIcon(dot));
        top->setSizeHint(0, QSize(0, e * 2.6));
        for (const Project &p : Store::projects(c.id, m_archived->isChecked())) {
            const int used = Store::minutesOn(p.id);
            QString detail = p.rate >= 0 ? tr("%1/h").arg(Money::format(p.rate, c.currency)) : tr("client's rate");
            if (p.budget)
                detail += tr(" · %1 of %2 h").arg(used / 60).arg(p.budget / 60);
            else
                detail += tr(" · %1 h").arg(used / 60);
            auto item = new QTreeWidgetItem(top, {p.name + (p.archived ? tr(" (archived)") : QString()), detail});
            item->setData(0, Qt::UserRole, p.id);
            item->setData(0, Qt::UserRole + 1, -p.id);
            QPixmap pd(e / 2, e / 2);
            pd.fill(QColor(p.color));
            item->setIcon(0, QIcon(pd));
            item->setSizeHint(0, QSize(0, e * 1.8));
            if (p.budget && used > p.budget)
                item->setForeground(1, QColor(0xdc, 0x26, 0x26));
            if (-p.id == current)
                m_tree->setCurrentItem(item);
        }
        if (c.id == current)
            m_tree->setCurrentItem(top);
    }
    m_tree->expandAll();
}

void ClientsPage::edit(QTreeWidgetItem *item)
{
    const qint64 id = item->data(0, Qt::UserRole).toLongLong();
    if (!item->parent()) {
        ClientDialog dialog(Store::client(id), this);
        if (dialog.exec() == QDialog::Accepted) {
            Store::saveClient(dialog.client());
            emit changed();
        }
    } else {
        ProjectDialog dialog(Store::project(id), this);
        if (dialog.exec() == QDialog::Accepted) {
            Store::saveProject(dialog.project());
            emit changed();
        }
    }
}

void ClientsPage::remove()
{
    QTreeWidgetItem *item = m_tree->currentItem();
    if (!item)
        return;
    const qint64 id = item->data(0, Qt::UserRole).toLongLong();
    const bool isClient = !item->parent();
    const QString name = isClient ? Store::client(id).name : Store::project(id).name;
    if (QMessageBox::question(this, tr("Delete"), isClient ? tr("Delete %1, their projects and time?").arg(name)
                                                           : tr("Delete the project %1 and its time?").arg(name))
        != QMessageBox::Yes)
        return;
    const bool deleted = isClient ? Store::removeClient(id) : Store::removeProject(id);
    if (!deleted)
        QMessageBox::information(this, tr("Archived"), tr("%1 has been invoiced, so it's archived instead: its invoices stay.").arg(name));
    emit changed();
}
