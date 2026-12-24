#include "workpage.h"

#include "cardlist.h"
#include "store.h"

#include <QCoreApplication>
#include <QDate>
#include <QLocale>
#include <QVBoxLayout>

using kit::em;

WorkPage::WorkPage(Store *store, QWidget *parent)
    : ScrollPage(44, parent), m_store(store), m_intro(kit::wrapped({}, kit::colors().muted)), m_groups(new QVBoxLayout)
{
    column()->setSpacing(em(0.5));
    column()->addWidget(kit::label(tr("My work"), {}, 1.6, QFont::Bold));
    column()->addWidget(m_intro);
    column()->addLayout(m_groups);
    m_groups->setSpacing(em(0.4));
    connect(store, &Store::changed, this, &WorkPage::refresh);
    connect(store, &Store::settingsChanged, this, &WorkPage::refresh);
    refresh();
}

void WorkPage::refresh()
{
    const kit::Colors &c = kit::colors();
    m_intro->setText(tr("Cards with %1 on them, across your boards.").arg(m_store->me()));
    kit::clear(m_groups);
    const QVariantList groups = m_store->myWork();
    if (groups.isEmpty())
        m_groups->addWidget(kit::label(tr("Nothing on your plate."), c.muted));
    for (const QVariant &g : groups) {
        const QString name = g.toMap().value(QStringLiteral("group")).toString();
        const QVariantList cards = g.toMap().value(QStringLiteral("cards")).toList();
        QLabel *title = kit::label(QStringLiteral("%1  %2").arg(name).arg(cards.size()), name == QCoreApplication::translate("Store", "Overdue") ? Theme::late : c.ink, 1, QFont::Bold);
        title->setContentsMargins(0, em(0.6), 0, 0);
        m_groups->addWidget(title);
        for (const QVariant &v : cards) {
            const QVariantMap card = v.toMap();
            auto box = new Card;
            box->setCursor(Qt::PointingHandCursor);
            box->body()->setContentsMargins(em(0.5), em(0.5), em(0.7), em(0.5));
            auto row = new QHBoxLayout;
            row->setSpacing(em(0.6));
            auto stripe = new QLabel;
            stripe->setFixedWidth(em(0.35));
            stripe->setStyleSheet(QStringLiteral("background: %1; border-radius: %2px;").arg(card.value(QStringLiteral("boardColor")).toString()).arg(em(0.35) / 2));
            auto words = new QVBoxLayout;
            words->setSpacing(0);
            words->addWidget(kit::wrapped(card.value(QStringLiteral("title")).toString()));
            words->addWidget(new ElideLabel(card.value(QStringLiteral("boardName")).toString() + QStringLiteral(" · ") + card.value(QStringLiteral("columnName")).toString(), c.muted, 0.85));
            row->addWidget(stripe);
            row->addLayout(words, 1);
            const QString due = card.value(QStringLiteral("due")).toString();
            if (!due.isEmpty())
                row->addWidget(kit::label(QLocale().toString(QDate::fromString(due, Qt::ISODate), QStringLiteral("d MMM")),
                                          Theme::due(card.value(QStringLiteral("dueState")).toString(), c.muted)));
            box->body()->addLayout(row);
            connect(box, &Card::clicked, this, [this, card] { emit openCard(card.value(QStringLiteral("boardId")).toString(), card.value(QStringLiteral("id")).toString()); });
            m_groups->addWidget(box);
        }
    }
}
