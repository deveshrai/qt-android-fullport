// A timer (it keeps running when the app closes: the start is saved) and the week's time,
// grouped by day. Tap an entry to edit it.
#include "pages.h"

#include "dialogs.h"
#include "money.h"
#include "store.h"
#include "widgets.h"

#include <QComboBox>
#include <QDateTime>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

TimePage::TimePage(QWidget *parent)
    : QWidget(parent)
{
    const int e = em(this);
    const QDate today = QDate::currentDate();
    m_monday = today.addDays(1 - today.dayOfWeek());

    auto add = new QPushButton(tr("Add time"));
    auto col = new QVBoxLayout(this);
    col->setContentsMargins(e, e, e, e);
    col->setSpacing(e * 0.8);
    col->addWidget(pageTitle(tr("Time"), add));

    // The timer.
    auto timer = new Card;
    auto grid = new QGridLayout;
    m_project = new QComboBox;
    m_note = new QLineEdit;
    m_note->setPlaceholderText(tr("What are you working on?"));
    m_elapsed = new QLabel(QStringLiteral("0:00:00"));
    m_elapsed->setObjectName(QStringLiteral("timer"));
    m_start = new QPushButton(tr("Start"));
    m_start->setObjectName(QStringLiteral("primary"));
    grid->addWidget(m_project, 0, 0);
    grid->addWidget(m_note, 1, 0);
    grid->addWidget(m_elapsed, 0, 1, Qt::AlignRight);
    grid->addWidget(m_start, 1, 1);
    grid->setColumnStretch(0, 1);
    timer->body()->addLayout(grid);
    col->addWidget(timer);

    // The week.
    auto prev = new QPushButton(QStringLiteral("‹"));
    auto next = new QPushButton(QStringLiteral("›"));
    auto thisWeek = new QPushButton(tr("This week"));
    for (QPushButton *b : {prev, next})
        b->setFixedWidth(e * 2.2);
    m_week = new QLabel;
    m_week->setObjectName(QStringLiteral("strong"));
    m_total = new QLabel;
    m_total->setObjectName(QStringLiteral("muted"));
    auto weekRow = new QHBoxLayout;
    weekRow->addWidget(prev);
    weekRow->addWidget(m_week);
    weekRow->addWidget(next);
    weekRow->addStretch();
    weekRow->addWidget(thisWeek);
    col->addLayout(weekRow);
    col->addWidget(m_total);

    m_list = new QTreeWidget;
    m_list->setColumnCount(3);
    m_list->setHeaderHidden(true);
    m_list->setRootIsDecorated(false);
    m_list->setIndentation(0);
    m_list->setUniformRowHeights(false);
    m_list->header()->setStretchLastSection(false);
    m_list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_list->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    touchScroll(m_list);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    col->addWidget(m_list, 1);

    m_clock = new QTimer(this);
    m_clock->setInterval(1000);
    connect(m_clock, &QTimer::timeout, this, &TimePage::tick);
    connect(m_start, &QPushButton::clicked, this, &TimePage::startStop);
    connect(prev, &QPushButton::clicked, this, [this] { m_monday = m_monday.addDays(-7); refresh(); });
    connect(next, &QPushButton::clicked, this, [this] { m_monday = m_monday.addDays(7); refresh(); });
    connect(thisWeek, &QPushButton::clicked, this, [this] {
        m_monday = QDate::currentDate().addDays(1 - QDate::currentDate().dayOfWeek());
        refresh();
    });
    connect(add, &QPushButton::clicked, this, [this] {
        Entry e;
        e.projectId = m_project->currentData().toLongLong();
        e.day = QDate::currentDate();
        EntryDialog dialog(e, this);
        if (dialog.exec() == QDialog::Accepted) {
            Store::saveEntry(dialog.entry());
            emit changed();
        }
    });
    connect(m_list, &QTreeWidget::itemClicked, this, &TimePage::edit);
}

void TimePage::resizeEvent(QResizeEvent *)
{
    const bool narrow = width() < 40 * em(this);
    if (narrow != m_narrow) {
        m_narrow = narrow;
        refresh();
    }
}

void TimePage::refresh()
{
    const qint64 running = Store::setting(QStringLiteral("timer_project")).toLongLong();
    fillProjects(m_project, running ? running : m_project->currentData().toLongLong());
    const bool on = !Store::setting(QStringLiteral("timer_start")).isEmpty();
    if (on)
        m_note->setText(Store::setting(QStringLiteral("timer_note")));
    m_start->setText(on ? tr("Stop") : tr("Start"));
    m_start->setProperty("running", on);
    m_start->style()->unpolish(m_start);
    m_start->style()->polish(m_start);
    m_project->setEnabled(!on);
    on ? m_clock->start() : m_clock->stop();
    tick();

    const QLocale en(QLocale::English);
    const QDate sunday = m_monday.addDays(6);
    m_week->setText(en.toString(m_monday, QStringLiteral("d MMM")) + QStringLiteral(" – ") + en.toString(sunday, QStringLiteral("d MMM yyyy")));
    const QList<Entry> week = Store::entries(m_monday, sunday);
    int total = 0, billable = 0;
    for (const Entry &x : week) {
        total += x.minutes;
        billable += x.billable ? x.minutes : 0;
    }
    m_total->setText(tr("%1 · %2 billable").arg(Money::hours(total), Money::hours(billable)));

    m_list->clear();
    m_list->setColumnHidden(1, m_narrow);
    QTreeWidgetItem *dayItem = nullptr;
    QDate current;
    int dayTotal = 0;
    const int e = em(this);
    for (const Entry &x : week) {
        if (x.day != current) {
            if (dayItem)
                dayItem->setText(2, Money::hours(dayTotal));
            current = x.day;
            dayTotal = 0;
            dayItem = new QTreeWidgetItem(m_list, {en.toString(x.day, QStringLiteral("dddd d MMMM"))});
            QFont f = dayItem->font(0);
            f.setBold(true);
            for (int c = 0; c < 3; ++c) {
                dayItem->setFont(c, f);
                dayItem->setBackground(c, QColor(0xf3, 0xf4, 0xf6));
            }
            dayItem->setFlags(Qt::ItemIsEnabled);
        }
        dayTotal += x.minutes;
        const Project p = Store::project(x.projectId);
        const QString client = Store::client(p.clientId).name;
        QString what = client + QStringLiteral(" · ") + p.name;
        QString extra = x.note;
        if (x.invoiceId)
            extra += (extra.isEmpty() ? QString() : QStringLiteral(" · ")) + tr("on %1").arg(Store::invoice(x.invoiceId).number);
        else if (!x.billable)
            extra += (extra.isEmpty() ? QString() : QStringLiteral(" · ")) + tr("not billable");
        auto item = new QTreeWidgetItem(m_list, {m_narrow ? what + QLatin1Char('\n') + extra : what, extra, Money::hours(x.minutes)});
        item->setData(0, Qt::UserRole, x.id);
        item->setSizeHint(0, QSize(0, m_narrow ? e * 2.6 : e * 1.8));
        QPixmap dot(e / 2, e / 2);
        dot.fill(QColor(p.color));
        item->setIcon(0, QIcon(dot));
        item->setForeground(1, QColor(0x6b, 0x72, 0x80));
        if (!x.billable)
            item->setForeground(2, QColor(0x9c, 0xa3, 0xaf));
    }
    if (dayItem)
        dayItem->setText(2, Money::hours(dayTotal));
    if (week.isEmpty())
        new QTreeWidgetItem(m_list, {tr("No time this week. Start the timer or add time.")});
}

void TimePage::tick()
{
    const QDateTime start = QDateTime::fromString(Store::setting(QStringLiteral("timer_start")), Qt::ISODate);
    const qint64 s = start.isValid() ? start.secsTo(QDateTime::currentDateTimeUtc()) : 0;
    m_elapsed->setText(QStringLiteral("%1:%2:%3").arg(s / 3600).arg(s / 60 % 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0')));
}

void TimePage::startStop()
{
    const QString started = Store::setting(QStringLiteral("timer_start"));
    if (started.isEmpty()) {
        if (!m_project->count())
            return;
        Store::setSetting(QStringLiteral("timer_project"), m_project->currentData().toString());
        Store::setSetting(QStringLiteral("timer_note"), m_note->text());
        Store::setSetting(QStringLiteral("timer_start"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    } else {
        const QDateTime start = QDateTime::fromString(started, Qt::ISODate);
        Entry e;
        e.projectId = Store::setting(QStringLiteral("timer_project")).toLongLong();
        e.day = start.toLocalTime().date();
        e.minutes = std::max<qint64>(1, (start.secsTo(QDateTime::currentDateTimeUtc()) + 30) / 60);
        e.note = m_note->text().trimmed();
        Store::saveEntry(e);
        Store::setSetting(QStringLiteral("timer_start"), QString());
        Store::setSetting(QStringLiteral("timer_note"), QString());
        m_note->clear();
    }
    emit changed();
}

void TimePage::edit(QTreeWidgetItem *item)
{
    const qint64 id = item->data(0, Qt::UserRole).toLongLong();
    if (!id)
        return;
    Entry entry;
    for (const Entry &x : Store::entries(m_monday, m_monday.addDays(6)))
        if (x.id == id)
            entry = x;
    EntryDialog dialog(entry, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (dialog.deleted())
        Store::removeEntry(id);
    else
        Store::saveEntry(dialog.entry());
    emit changed();
}
