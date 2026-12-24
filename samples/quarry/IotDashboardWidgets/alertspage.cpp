#include "alertspage.h"

#include "hub.h"

#include <QPushButton>
#include <QVBoxLayout>

using kit::em;

AlertsPage::AlertsPage(Hub *hub, QWidget *parent)
    : ScrollPage(0, parent), m_hub(hub), m_list(new QVBoxLayout)
{
    auto head = new QHBoxLayout;
    head->addWidget(kit::label(tr("Alerts"), Qt::white, 1.8, QFont::Bold), 1);
    auto clear = new QPushButton(tr("Clear the ended ones"));
    head->addWidget(clear);
    column()->addLayout(head);
    m_list->setSpacing(em(0.4));
    column()->addLayout(m_list);
    connect(clear, &QPushButton::clicked, hub, &Hub::clearAlerts);
    connect(hub, &Hub::alertsChanged, this, &AlertsPage::refresh);
    refresh();
}

static QString clock(const QVariant &ms) { return QDateTime::fromMSecsSinceEpoch(ms.toLongLong()).toString(QStringLiteral("HH:mm:ss")); }

void AlertsPage::refresh()
{
    kit::clear(m_list);
    const QVariantList alerts = m_hub->alerts();
    if (alerts.isEmpty())
        m_list->addWidget(kit::wrapped(tr("No alerts. Give a tile limits (✏️ on the tile) and readings past them show here."), kit::colors().muted));
    for (const QVariant &v : alerts) {
        const QVariantMap a = v.toMap();
        const bool active = a.value(QStringLiteral("active")).toBool();
        auto box = new Card;
        if (active)
            box->setFill(QColor(0x3b, 0x14, 0x14), QColor(0xef, 0x44, 0x44));
        box->body()->setContentsMargins(em(0.7), em(0.5), em(0.7), em(0.5));
        box->body()->setSpacing(0);
        box->body()->addWidget(kit::wrapped(a.value(QStringLiteral("message")).toString(), Qt::white));
        box->body()->addWidget(kit::wrapped(active ? tr("Since %1 · still on").arg(clock(a.value(QStringLiteral("since"))))
                                                   : tr("Since %1 · ended %2").arg(clock(a.value(QStringLiteral("since"))), clock(a.value(QStringLiteral("ended")))),
                                            QColor(0x94, 0xa3, 0xb8), 0.9));
        m_list->addWidget(box);
    }
}
