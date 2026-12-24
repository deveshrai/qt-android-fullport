#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "kit.h"
#include "stockdata.h"
#include "watchlist.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QHeaderView>
#include <QLocale>
#include <QTimer>
#include <QUrl>

#include <cmath>

using kit::em;

static const QLocale en(QLocale::English, QLocale::UnitedStates);

static QString number(const QVariant &v, int decimals = 2) { return !v.isValid() || std::isnan(v.toDouble()) ? QStringLiteral("–") : en.toString(v.toDouble(), 'f', decimals); }

static QString volume(const QVariant &value)
{
    const double v = value.toDouble();
    return v >= 1e9 ? number(v / 1e9) + QStringLiteral(" B") : v >= 1e6 ? number(v / 1e6) + QStringLiteral(" M") : v >= 1e3 ? number(v / 1e3, 1) + QStringLiteral(" K") : number(v, 0);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_stocks(new StockData(this))
    , m_watch(new WatchModel(this))
{
    ui->setupUi(this);
    kit::letShrink(this);
    kit::fingerScroll(ui->page);
    ui->row->setContentsMargins(0, 0, 0, 0);
    ui->row->setSpacing(0);
    ui->sidebar->setFixedWidth(em(16));
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->column->setAlignment(Qt::AlignTop);
    ui->resultColumn->setContentsMargins(0, 0, 0, 0);
    ui->resultColumn->setSpacing(em(0.7));
    ui->body->setSpacing(em(0.8));
    ui->body->setStretch(0, 3);
    ui->body->setStretch(1, 2);
    ui->content->setAutoFillBackground(false);
    ui->result->hide();
    ui->sidebarTitle->setFont(kit::font(1.4, QFont::Bold));
    ui->name->setFont(kit::font(1.7, QFont::Bold));
    ui->price->setFont(kit::font(2.6, QFont::DemiBold));
    ui->change->setFont(kit::font(1, QFont::Bold));
    for (QLabel *l : {ui->chartTitle, ui->companyTitle, ui->historyTitle})
        l->setFont(kit::font(0.85, QFont::Bold));
    for (QLabel *l : {ui->market, ui->message, ui->chartTitle, ui->companyTitle, ui->historyTitle, ui->industryLabel, ui->registeredLabel, ui->addressLabel,
                      ui->incorporatedLabel, ui->reportLabel, ui->openLabel, ui->previousCloseLabel, ui->dayRangeLabel, ui->yearRangeLabel, ui->volumeLabel, ui->sectorLabel})
        kit::setInk(l, kit::colors().muted);
    for (ElideLabel *l : {ui->open, ui->previousClose, ui->dayRange, ui->yearRange, ui->volume, ui->sector})
        l->setFont(kit::font(1.15, QFont::DemiBold));
    for (QGridLayout *g : {ui->stats, ui->links})
        for (int c : {0, 1})
            g->setColumnStretch(c, 1);
    ui->company->setVerticalSpacing(em(0.4));
    ui->company->setHorizontalSpacing(em());

    // The watchlist, as rows and as chips.
    ui->watchlist->setModel(m_watch);
    ui->watchlist->setItemDelegate(new WatchRowDelegate(ui->watchlist));
    ui->watchlist->setMouseTracking(true);
    ui->strip->setModel(m_watch);
    ui->strip->setItemDelegate(new WatchChipDelegate(ui->strip));
    ui->strip->setFlow(QListView::LeftToRight);
    ui->strip->setFixedHeight(em(2.3));
    ui->strip->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (QListView *view : {ui->watchlist, ui->strip}) {
        view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
        view->setEditTriggers(QAbstractItemView::NoEditTriggers);
        kit::fingerScroll(view);
        connect(view, &QListView::clicked, this, [this](const QModelIndex &i) { show(i.data(WatchModel::SymbolRole).toString()); });
    }
    connect(m_stocks, &StockData::quoted, m_watch, &WatchModel::setQuote);
    auto refresh = [this] {
        for (int i = 0; i < m_watch->rowCount(); ++i)
            m_stocks->quote(m_watch->index(i).data(WatchModel::SymbolRole).toString());
    };
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, refresh);
    timer->start(60000);
    refresh();

    // The search and the range.
    ui->range->setItems({QStringLiteral("1M"), QStringLiteral("3M"), QStringLiteral("6M"), QStringLiteral("1Y"), QStringLiteral("5Y")});
    ui->range->setCurrent(3);
    ui->range->setAccented(true);
    ui->range->setMaximumWidth(em(26));
    connect(ui->range, &Segmented::chosen, this, [this](int range) {
        if (!m_ticker.isEmpty())
            m_stocks->load(m_ticker, range);
    });
    kit::setPrimary(ui->go);
    connect(ui->go, &QPushButton::clicked, this, [this] {
        show(ui->search->text());
        ui->search->clear();
    });
    connect(ui->search, &QLineEdit::returnPressed, ui->go, &QPushButton::click);
    connect(m_stocks, &StockData::loaded, this, &MainWindow::showData);
    connect(m_stocks, &StockData::failed, this, [this](const QString &, const QString &message) { say(message); });
    for (const auto &[button, key] : {std::pair{ui->yahoo, "yahoo"}, {ui->sec, "sec"}, {ui->annualReport, "report"}, {ui->website, "website"}})
        connect(button, &QPushButton::clicked, this, [this, key = key] { QDesktopServices::openUrl(QUrl(m_links.value(QLatin1String(key)).toString())); });

    ui->history->setColumnCount(6);
    ui->history->setHorizontalHeaderLabels({tr("Date"), tr("Open"), tr("High"), tr("Low"), tr("Close"), tr("Volume")});
    for (int c = 0; c < 6; ++c)
        ui->history->horizontalHeaderItem(c)->setTextAlignment((c ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    ui->history->verticalHeader()->hide();
    ui->history->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->history->setShowGrid(false);
    ui->history->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->history->setSelectionMode(QAbstractItemView::NoSelection);
    ui->history->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    ui->history->setMinimumHeight(em(20));
    kit::fingerScroll(ui->history);
    say({});
    arrange();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::say(const QString &message)
{
    ui->message->setText(message);
    ui->message->setVisible(!message.isEmpty());
}

void MainWindow::show(const QString &text)
{
    const QString ticker = StockData::normalize(text);
    if (ticker.isEmpty()) {
        say(tr("“%1” isn't a ticker.").arg(text));
        return;
    }
    m_ticker = ticker;
    for (QListView *view : {ui->watchlist, ui->strip}) {
        const QModelIndex i = m_watch->indexOf(ticker);
        view->clearSelection();
        if (i.isValid())
            view->setCurrentIndex(i);
    }
    say(tr("Looking up %1…").arg(ticker));
    m_stocks->load(ticker, ui->range->current());
}

void MainWindow::showData(const QVariantMap &data)
{
    say({});
    ui->result->show();
    const QVariantMap q = data.value(QStringLiteral("quote")).toMap(), company = data.value(QStringLiteral("company")).toMap();
    auto quote = [&q](const char *key) { return q.value(QLatin1String(key)); };
    auto about = [&company](const char *key) { const QString v = company.value(QLatin1String(key)).toString(); return v.isEmpty() ? QStringLiteral("–") : v; };
    const bool up = quote("change").toDouble() >= 0;
    ui->name->setText(quote("name").toString());
    ui->market->setText(QStringList{quote("symbol").toString(), quote("exchange").toString(), quote("currency").toString()}.join(QStringLiteral(" · ")));
    ui->price->setText(number(quote("price")));
    ui->change->setText(QStringLiteral("%1%2 (%3%)").arg(up ? QStringLiteral("+") : QStringLiteral("−"), number(qAbs(quote("change").toDouble())), number(qAbs(quote("changePercent").toDouble()))));
    ui->change->setStyleSheet(QStringLiteral("background: %1; color: %2; border-radius: %3px; padding: %4px %5px;")
                                  .arg(up ? QStringLiteral("#14532d") : QStringLiteral("#7f1d1d"), up ? QStringLiteral("#4ade80") : QStringLiteral("#fca5a5")).arg(em(0.4)).arg(em(0.2)).arg(em(0.5)));
    auto range = [&](const char *low, const char *high) { return number(quote(low)) + QStringLiteral(" – ") + number(quote(high)); };
    ui->open->setText(number(quote("open")));
    ui->previousClose->setText(number(quote("previousClose")));
    ui->dayRange->setText(range("dayLow", "dayHigh"));
    ui->yearRange->setText(range("yearLow", "yearHigh"));
    ui->volume->setText(volume(quote("volume")));
    ui->sector->setText(about("sector"));
    ui->industry->setText(about("industry"));
    ui->registered->setText(about("secName"));
    ui->address->setText(about("address"));
    ui->incorporated->setText(about("incorporated"));
    ui->report->setText(company.value(QStringLiteral("reportForm")).toString().isEmpty() ? QStringLiteral("–") : about("reportForm") + QStringLiteral(", ") + about("reportDate"));
    m_links = data.value(QStringLiteral("links")).toMap();
    for (const auto &[button, key] : {std::pair{ui->yahoo, "yahoo"}, {ui->sec, "sec"}, {ui->annualReport, "report"}, {ui->website, "website"}})
        button->setEnabled(!m_links.value(QLatin1String(key)).toString().isEmpty());

    const QVariantList bars = data.value(QStringLiteral("bars")).toList();
    ui->chart->setBars(bars);
    ui->historyTitle->setText(ui->range->current() == 4 ? tr("WEEKLY HISTORY") : tr("DAILY HISTORY"));
    ui->history->setRowCount(int(bars.size()));
    for (int row = 0; row < bars.size(); ++row) { // newest first
        const QVariantMap b = bars.at(bars.size() - 1 - row).toMap();
        const QStringList cells{en.toString(QDateTime::fromMSecsSinceEpoch(b.value(QStringLiteral("time")).toLongLong()).date(), QStringLiteral("d MMM yyyy")),
                                number(b.value(QStringLiteral("open"))), number(b.value(QStringLiteral("high"))), number(b.value(QStringLiteral("low"))),
                                number(b.value(QStringLiteral("close"))), volume(b.value(QStringLiteral("volume")))};
        for (int c = 0; c < cells.size(); ++c) {
            auto item = new QTableWidgetItem(cells.at(c));
            item->setTextAlignment((c ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
            ui->history->setItem(row, c, item);
        }
    }
}

void MainWindow::arrange()
{
    const bool wide = m_wide;
    ui->sidebar->setVisible(wide);
    ui->strip->setVisible(!wide);
    ui->body->setDirection(width() >= em(62) ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    ui->history->setColumnHidden(2, !wide);
    ui->history->setColumnHidden(3, !wide);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    m_wide = width() >= em(42);
    arrange();
    QMainWindow::resizeEvent(event);
}
