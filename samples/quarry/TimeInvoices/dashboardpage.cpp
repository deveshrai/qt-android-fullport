// Hours this week against a goal, unbilled time, what's outstanding and overdue, what's been
// paid this year, payments by month, invoices waiting for payment and the latest time.
#include "pages.h"

#include "money.h"
#include "store.h"
#include "widgets.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QLocale>
#include <QScrollArea>
#include <QScroller>
#include <QTreeWidget>
#include <QVBoxLayout>

void touchScroll(QAbstractScrollArea *area)
{
#ifdef Q_OS_ANDROID
    QScroller::grabGesture(area->viewport(), QScroller::LeftMouseButtonGesture);
#else
    Q_UNUSED(area)
#endif
}

QWidget *pageTitle(const QString &text, QWidget *right)
{
    auto w = new QWidget;
    auto row = new QHBoxLayout(w);
    row->setContentsMargins(0, 0, 0, 0);
    auto t = new QLabel(text);
    t->setObjectName(QStringLiteral("pageTitle"));
    row->addWidget(t, 1);
    if (right)
        row->addWidget(right);
    return w;
}

static QTreeWidget *plainList(int columns)
{
    auto list = new QTreeWidget;
    list->setColumnCount(columns);
    list->setHeaderHidden(true);
    list->setRootIsDecorated(false);
    list->setFrameShape(QFrame::NoFrame);
    list->setSelectionMode(QAbstractItemView::NoSelection);
    list->setFocusPolicy(Qt::NoFocus);
    list->header()->setStretchLastSection(false);
    list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < columns; ++c)
        list->header()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    return list;
}

// A list as tall as its rows (the page scrolls, not the list).
static void fitHeight(QTreeWidget *list)
{
    int h = 0;
    for (int i = 0; i < list->topLevelItemCount(); ++i)
        h += list->sizeHintForRow(0) > 0 ? list->visualItemRect(list->topLevelItem(i)).height() : 0;
    list->setFixedHeight(std::max(h, list->fontMetrics().height() * 2) + 4);
}

DashboardPage::DashboardPage(QWidget *parent)
    : QWidget(parent)
{
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    touchScroll(scroll);
    auto content = new QWidget;
    scroll->setWidget(content);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll);

    auto col = new QVBoxLayout(content);
    const int e = em(this);
    col->setContentsMargins(e, e, e, e);
    col->setSpacing(e);
    col->addWidget(pageTitle(tr("Dashboard")));
    m_tiles = new QGridLayout;
    m_tiles->setSpacing(e * 0.8);
    m_hours = new StatTile(tr("Hours this week"));
    m_unbilled = new StatTile(tr("Unbilled"));
    m_outstanding = new StatTile(tr("Outstanding"));
    m_paid = new StatTile(tr("Paid this year"));
    col->addLayout(m_tiles);

    m_chartCard = new Card(tr("Paid by month"));
    m_chart = new BarChart;
    m_chartCard->body()->addWidget(m_chart);
    col->addWidget(m_chartCard);

    m_lower = new QGridLayout;
    m_lower->setSpacing(e * 0.8);
    m_waiting = new Card(tr("Waiting for payment"));
    m_waitingList = plainList(3);
    m_waiting->body()->addWidget(m_waitingList);
    m_waiting->body()->addStretch();
    m_latest = new Card(tr("Latest time"));
    m_latestList = plainList(2);
    m_latest->body()->addWidget(m_latestList);
    m_latest->body()->addStretch();
    col->addLayout(m_lower);
    col->addStretch(1);

    connect(m_waitingList, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item) {
        emit openInvoice(item->data(0, Qt::UserRole).toLongLong());
    });
    connect(m_latestList, &QTreeWidget::itemClicked, this, [this] { emit showTime(); });
    relayout();
}

void DashboardPage::resizeEvent(QResizeEvent *)
{
    relayout();
}

void DashboardPage::relayout()
{
    const int columns = width() >= 50 * em(this) ? 4 : width() >= 26 * em(this) ? 2 : 1;
    if (columns == m_columns)
        return;
    m_columns = columns;
    const QList<QWidget *> tiles{m_hours, m_unbilled, m_outstanding, m_paid};
    for (int i = 0; i < tiles.size(); ++i)
        m_tiles->addWidget(tiles[i], i / columns, i % columns);
    for (int c = 0; c < 4; ++c)
        m_tiles->setColumnStretch(c, c < columns ? 1 : 0);
    const bool side = columns == 4;
    m_lower->addWidget(m_waiting, 0, 0);
    m_lower->addWidget(m_latest, side ? 0 : 1, side ? 1 : 0);
    m_lower->setColumnStretch(0, 1);
    m_lower->setColumnStretch(1, side ? 1 : 0);
}

void DashboardPage::refresh()
{
    const QDate today = QDate::currentDate();
    const QDate monday = today.addDays(1 - today.dayOfWeek());
    const QString home = Store::setting(QStringLiteral("currency"), QStringLiteral("USD"));
    const QLocale en(QLocale::English);

    const int minutes = Store::minutesBetween(monday, monday.addDays(6));
    const int goal = Store::intSetting(QStringLiteral("weekly_goal"), 30);
    m_hours->set(Money::hours(minutes), tr("of a %1 h goal").arg(goal), goal ? minutes * 100 / (goal * 60) : -1);

    const auto unbilled = Store::unbilled();
    m_unbilled->set(moneyByCurrency(unbilled, home), tr("Time not yet on an invoice"));
    int overdue = 0;
    const auto outstanding = Store::outstanding(&overdue);
    m_outstanding->set(moneyByCurrency(outstanding, home), overdue ? tr("%n overdue", nullptr, overdue) : tr("Nothing overdue"), -1,
                       overdue ? QColor(0xdc, 0x26, 0x26) : QColor());
    m_paid->set(moneyByCurrency(Store::paidSince(QDate(today.year(), 1, 1)), home), tr("Since 1 January"), -1, QColor(0x05, 0x96, 0x69));

    QList<QPair<QString, qint64>> bars;
    for (const auto &m : Store::paidByMonth(home, 6))
        bars.append({en.toString(m.first, QStringLiteral("MMM")), m.second});
    m_chart->setBars(bars, [home](qint64 v) { return Money::format(v, home).section(QLatin1Char('.'), 0, 0); });
    m_chartCard->findChild<QLabel *>(QStringLiteral("cardTitle"))->setText(tr("PAID BY MONTH (%1)").arg(home));

    m_waitingList->clear();
    for (const Invoice &i : Store::invoices()) {
        if (i.status != u"sent")
            continue;
        auto item = new QTreeWidgetItem(m_waitingList, {Store::client(i.clientId).name + QStringLiteral("\n") + i.number,
                                                        Money::format(Store::totals(i.id).total, i.currency),
                                                        i.overdue() ? tr("Overdue") : tr("Due %1").arg(en.toString(i.due, QStringLiteral("d MMM")))});
        item->setData(0, Qt::UserRole, i.id);
        item->setForeground(2, QColor(statusColor(i.overdue() ? QStringLiteral("Overdue") : QStringLiteral("Sent"))));
    }
    if (!m_waitingList->topLevelItemCount())
        new QTreeWidgetItem(m_waitingList, {tr("Nothing waiting: every sent invoice is paid.")});
    fitHeight(m_waitingList);

    m_latestList->clear();
    const QList<Entry> latest = Store::entries(today.addDays(-30), today);
    for (int k = 0; k < std::min<qsizetype>(6, latest.size()); ++k) {
        const Entry &e = latest[k];
        const Project p = Store::project(e.projectId);
        auto item = new QTreeWidgetItem(m_latestList, {p.name + QStringLiteral(" · ") + e.note + QStringLiteral("\n") +
                                                           en.toString(e.day, QStringLiteral("dddd d MMM")),
                                                       Money::hours(e.minutes)});
        QPixmap dot(em(this) / 2, em(this) / 2);
        dot.fill(QColor(p.color));
        item->setIcon(0, QIcon(dot));
    }
    fitHeight(m_latestList);
}
