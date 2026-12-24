#include "kanbancolumn.h"

#include "cardlist.h"
#include "kit.h"
#include "store.h"
#include "ui_column.h"

#include <QDialog>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>

using kit::em;

KanbanColumn::KanbanColumn(Store *store, const QString &boardId, QWidget *parent)
    : QFrame(parent), m_store(store), m_boardId(boardId), m_name(new ElideLabel({}, {}, 1, QFont::Bold)), m_count(kit::label()),
      m_list(new CardList), m_add(new QLineEdit)
{
    auto col = new QVBoxLayout(this);
    col->setContentsMargins(em(0.6), em(0.4), em(0.6), em(0.6));
    col->setSpacing(em(0.4));
    auto head = new QHBoxLayout;
    m_menuButton = new QToolButton;
    m_menuButton->setText(QStringLiteral("⋯"));
    m_menuButton->setToolTip(tr("Rename, limit, move or delete the column"));
    connect(m_menuButton, &QToolButton::clicked, this, &KanbanColumn::showMenu);
    head->addWidget(m_name, 1);
    head->addWidget(m_count);
    head->addWidget(m_menuButton);
    col->addLayout(head);
    col->addWidget(m_list, 1);
    m_add->setPlaceholderText(tr("+ Add a card"));
    connect(m_add, &QLineEdit::returnPressed, this, [this] {
        if (!m_store->addCard(m_boardId, id(), m_add->text()).isEmpty())
            m_add->clear();
    });
    col->addWidget(m_add);
}

void KanbanColumn::setColumn(const QVariantMap &column, const QList<QVariantMap> &shownCards, bool first, bool last)
{
    m_column = column;
    m_shown = shownCards;
    m_first = first;
    m_last = last;
    const int limit = column.value(QStringLiteral("wip")).toInt(), count = int(column.value(QStringLiteral("cards")).toList().size());
    const bool over = limit > 0 && count > limit;
    m_name->setText(column.value(QStringLiteral("name")).toString());
    m_count->setText(limit > 0 ? QStringLiteral("%1 / %2").arg(count).arg(limit) : QString::number(count));
    m_count->setFont(kit::font(1, over ? QFont::Bold : QFont::Normal));
    kit::setInk(m_count, over ? Theme::late : kit::colors().muted);
    m_list->setCards(shownCards);
}

// Search and filters may hide cards: the place is counted in all of them, without the
// carried one.
int KanbanColumn::dropIndex(const QPoint &globalPos, const QString &carriedId) const
{
    int row = m_list->rowAt(m_list->viewport()->mapFromGlobal(globalPos));
    while (row < m_shown.size() && m_shown.at(row).value(QStringLiteral("id")).toString() == carriedId)
        ++row; // before itself is before the one after it
    int index = 0;
    for (const QVariant &v : m_column.value(QStringLiteral("cards")).toList()) {
        const QString id = v.toMap().value(QStringLiteral("id")).toString();
        if (id == carriedId)
            continue;
        if (row < m_shown.size() && id == m_shown.at(row).value(QStringLiteral("id")).toString())
            break;
        ++index;
    }
    return index;
}

void KanbanColumn::showMenu()
{
    auto menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->addAction(tr("Rename…"), this, &KanbanColumn::edit);
    menu->addAction(tr("Move left"), this, [this] { m_store->moveColumn(m_boardId, id(), -1); })->setEnabled(!m_first);
    menu->addAction(tr("Move right"), this, [this] { m_store->moveColumn(m_boardId, id(), 1); })->setEnabled(!m_last);
    menu->addAction(tr("Delete column"), this, [this] { m_store->deleteColumn(m_boardId, id()); });
    const QWidget *button = m_menuButton;
    menu->popup(button->mapToGlobal(QPoint(button->width() - menu->sizeHint().width(), button->height())));
}

void KanbanColumn::edit()
{
    auto dialog = new QDialog(window());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    Ui::ColumnDialog form;
    form.setupUi(dialog);
    form.name->setText(m_column.value(QStringLiteral("name")).toString());
    form.limit->setValue(m_column.value(QStringLiteral("wip")).toInt());
    connect(dialog, &QDialog::accepted, m_store, [store = m_store, board = m_boardId, column = id(), name = form.name, limit = form.limit] {
        store->updateColumn(board, column, name->text(), limit->value());
    });
    dialog->open();
}

void KanbanColumn::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::column);
    p.drawRoundedRect(rect(), em(0.6), em(0.6));
}
