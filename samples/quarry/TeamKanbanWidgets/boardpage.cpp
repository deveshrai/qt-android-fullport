#include "boardpage.h"

#include "cardlist.h"
#include "kanbancolumn.h"
#include "kit.h"
#include "store.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QScrollBar>
#include <QTabBar>
#include <QToolButton>
#include <QVBoxLayout>

using kit::em;

BoardPage::BoardPage(Store *store, QWidget *parent)
    : QWidget(parent), m_store(store)
{
    auto col = new QVBoxLayout(this);
    col->setContentsMargins(em(0.7), em(0.7), em(0.7), em(0.7));
    col->setSpacing(em(0.6));

    m_head = new QHBoxLayout;
    m_head->setSpacing(em(0.5));
    auto back = new QToolButton;
    back->setText(QStringLiteral("‹"));
    back->setFont(kit::font(1.4));
    back->setToolTip(tr("All boards"));
    m_dot = new Dot(0.8);
    m_name = new ElideLabel({}, {}, 1.4, QFont::Bold);
    m_search = new QLineEdit;
    m_search->setPlaceholderText(tr("Search cards"));
    m_search->setClearButtonEnabled(true);
    m_mine = new Chip(tr("Mine"), kit::colors().accent, true);
    m_soon = new Chip(tr("Due soon"), Theme::soon, true);
    auto add = new QToolButton;
    add->setText(tr("+ Column"));
    m_head->addWidget(back);
    m_head->addWidget(m_dot);
    m_head->addWidget(m_name, 1);
    m_head->addWidget(m_search);
    m_head->addWidget(m_mine);
    m_head->addWidget(m_soon);
    m_head->addWidget(add);
    col->addLayout(m_head);

    m_tabs = new QTabBar; // a phone: a tab per column
    m_tabStrip = kit::strip(m_tabs);
    m_tabStrip->hide();
    col->addWidget(m_tabStrip);

    m_strip = new QScrollArea;
    m_strip->setWidgetResizable(true);
    m_strip->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto row = new QWidget;
    m_columnsRow = new QHBoxLayout(row);
    m_columnsRow->setContentsMargins(0, 0, 0, 0);
    m_columnsRow->setSpacing(em());
    m_columnsRow->addStretch();
    m_strip->setWidget(row);
    row->setAutoFillBackground(false);
    kit::fingerScroll(m_strip);
    col->addWidget(m_strip, 1);

    m_ghost = new QLabel(this);
    m_ghost->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_ghost->setFont(kit::font(1, QFont::Bold));
    m_ghost->setContentsMargins(em(0.6), 0, em(0.6), 0);
    m_ghost->setStyleSheet(QStringLiteral("background: %1; border: 2px solid %2; border-radius: %3px;")
                               .arg(kit::colors().base.name(), kit::colors().accent.name()).arg(em(0.4)));
    m_ghost->resize(em(16), em(2.6));
    m_ghost->hide();

    connect(back, &QToolButton::clicked, this, &BoardPage::back);
    connect(add, &QToolButton::clicked, this, [this] { m_store->addColumn(m_boardId, tr("New column")); });
    connect(m_search, &QLineEdit::textChanged, this, &BoardPage::refresh);
    connect(m_mine, &Chip::toggled, this, &BoardPage::refresh);
    connect(m_soon, &Chip::toggled, this, &BoardPage::refresh);
    connect(m_tabs, &QTabBar::currentChanged, this, &BoardPage::showColumns);
    connect(m_store, &Store::changed, this, &BoardPage::refresh);
}

void BoardPage::setBoard(const QString &id)
{
    if (id == m_boardId)
        return;
    m_boardId = id;
    qDeleteAll(m_columns);
    m_columns.clear();
    refresh();
    m_tabs->setCurrentIndex(0);
}

bool BoardPage::shows(const QVariantMap &card) const
{
    if (m_mine->isChecked() && card.value(QStringLiteral("personId")).toString() != m_myId)
        return false;
    if (m_soon->isChecked() && card.value(QStringLiteral("dueState")).toString().isEmpty())
        return false;
    const QString find = m_search->text().trimmed();
    if (find.isEmpty())
        return true;
    QString all = card.value(QStringLiteral("title")).toString() + QLatin1Char('\n') + card.value(QStringLiteral("notes")).toString();
    for (const QVariant &l : card.value(QStringLiteral("labels")).toList())
        all += QLatin1Char('\n') + l.toMap().value(QStringLiteral("name")).toString();
    return all.contains(find, Qt::CaseInsensitive);
}

void BoardPage::refresh()
{
    if (m_boardId.isEmpty())
        return;
    const QVariantMap board = m_store->board(m_boardId);
    if (board.isEmpty()) { // deleted, here or by someone else
        emit back();
        return;
    }
    m_myId = m_store->memberIdForMe(m_boardId);
    m_name->setText(board.value(QStringLiteral("name")).toString());
    m_dot->setColor(QColor(board.value(QStringLiteral("color")).toString()));

    // Keep the columns there are, so that their scrolling and what's being typed stay.
    const QVariantList columns = board.value(QStringLiteral("columns")).toList();
    QList<KanbanColumn *> old = m_columns;
    m_columns.clear();
    m_over = nullptr;
    for (int i = 0; i < columns.size(); ++i) {
        const QVariantMap data = columns.at(i).toMap();
        const QString id = data.value(QStringLiteral("id")).toString();
        KanbanColumn *column = nullptr;
        for (int k = 0; k < old.size() && !column; ++k)
            if (old.at(k)->id() == id)
                column = old.takeAt(k);
        if (!column) {
            column = new KanbanColumn(m_store, m_boardId);
            connect(column->list(), &CardList::opened, this, &BoardPage::openCard);
            connect(column->list(), &CardList::carryStarted, this, [this](const QVariantMap &card, const QPoint &pos) {
                m_carried = card.value(QStringLiteral("id")).toString();
                kit::pauseFingerScroll(m_strip, true); // the finger carries the card now, not the board
                m_ghost->setText(m_ghost->fontMetrics().elidedText(card.value(QStringLiteral("title")).toString(), Qt::ElideRight, m_ghost->width() - em(1.5)));
                m_ghost->show();
                m_ghost->raise();
                carryTo(pos);
            });
            connect(column->list(), &CardList::carryMoved, this, &BoardPage::carryTo);
            connect(column->list(), &CardList::carryEnded, this, [this](bool dropped) {
                m_ghost->hide();
                kit::pauseFingerScroll(m_strip, false);
                KanbanColumn *over = m_over;
                m_over = nullptr;
                if (!over)
                    return;
                over->list()->setDropRow(-1);
                if (dropped)
                    m_store->moveCard(m_boardId, m_carried, over->id(), over->dropIndex(m_ghost->mapToGlobal(m_ghost->rect().center()), m_carried));
            });
        }
        QList<QVariantMap> cards;
        for (const QVariant &c : data.value(QStringLiteral("cards")).toList())
            if (shows(c.toMap()))
                cards << c.toMap();
        column->setColumn(data, cards, i == 0, i == columns.size() - 1);
        m_columns << column;
    }
    for (KanbanColumn *gone : std::as_const(old)) {
        gone->hide();
        gone->deleteLater();
    }
    for (int i = 0; i < m_columns.size(); ++i)
        if (m_columnsRow->indexOf(m_columns.at(i)) != i)
            m_columnsRow->insertWidget(i, m_columns.at(i));

    const QSignalBlocker quiet(m_tabs);
    while (m_tabs->count() > m_columns.size())
        m_tabs->removeTab(m_tabs->count() - 1);
    for (int i = 0; i < m_columns.size(); ++i) {
        const QVariantMap data = columns.at(i).toMap();
        const QString text = QStringLiteral("%1 %2").arg(data.value(QStringLiteral("name")).toString()).arg(data.value(QStringLiteral("cards")).toList().size());
        if (i >= m_tabs->count())
            m_tabs->addTab(text);
        else if (m_tabs->tabText(i) != text)
            m_tabs->setTabText(i, text);
    }
    showColumns();
}

void BoardPage::setWide(bool wide)
{
    m_wide = wide;
    m_tabStrip->setVisible(!wide);
    // The search field: in the header, or on a line of its own.
    auto col = static_cast<QVBoxLayout *>(layout());
    if (wide) {
        m_head->insertWidget(3, m_search);
        m_search->setFixedWidth(em(14));
    } else {
        m_search->setMinimumWidth(0);
        m_search->setMaximumWidth(QWIDGETSIZE_MAX);
        col->insertWidget(1, m_search);
    }
    showColumns();
}

void BoardPage::showColumns()
{
    m_strip->setHorizontalScrollBarPolicy(m_wide ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
    for (int i = 0; i < m_columns.size(); ++i) {
        KanbanColumn *c = m_columns.at(i);
        c->setMinimumWidth(m_wide ? em(18) : 0);
        c->setMaximumWidth(m_wide ? em(18) : QWIDGETSIZE_MAX);
        c->setVisible(m_wide || i == m_tabs->currentIndex());
        m_columnsRow->setStretch(i, m_wide ? 0 : 1);
    }
    m_columnsRow->setStretch(int(m_columns.size()), m_wide ? 1 : 0);
}

void BoardPage::carryTo(const QPoint &globalPos)
{
    m_ghost->move(mapFromGlobal(globalPos) - m_ghost->rect().center());
    // Near an edge, the next columns come along.
    const int x = m_strip->mapFromGlobal(globalPos).x();
    if (x < em(2) || x > m_strip->width() - em(2))
        m_strip->horizontalScrollBar()->setValue(m_strip->horizontalScrollBar()->value() + (x < em(2) ? -em() : em()));

    KanbanColumn *over = nullptr;
    for (KanbanColumn *c : std::as_const(m_columns))
        if (c->isVisible() && c->rect().contains(c->mapFromGlobal(globalPos)))
            over = c;
    if (m_over && m_over != over)
        m_over->list()->setDropRow(-1);
    m_over = over;
    if (over)
        over->list()->setDropRow(over->list()->rowAt(over->list()->viewport()->mapFromGlobal(globalPos)));
}
