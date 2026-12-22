#include "window.h"

#include "pricechart.h"
#include "stockdata.h"

#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QScroller>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>

static const QLocale en(QLocale::English);

static QString number(double v, int decimals = 2) { return std::isnan(v) ? QStringLiteral("–") : en.toString(v, 'f', decimals); }

static QString volume(double v)
{
    if (v >= 1e9) return en.toString(v / 1e9, 'f', 2) + QStringLiteral(" B");
    if (v >= 1e6) return en.toString(v / 1e6, 'f', 2) + QStringLiteral(" M");
    if (v >= 1e3) return en.toString(v / 1e3, 'f', 1) + QStringLiteral(" K");
    return en.toString(v, 'f', 0);
}

static void touchScroll(QAbstractScrollArea *area)
{
#ifdef Q_OS_ANDROID
    QScroller::grabGesture(area->viewport(), QScroller::LeftMouseButtonGesture);
#else
    Q_UNUSED(area)
#endif
}

Window::Window(const QString &ticker, QWidget *parent)
    : QWidget(parent), m_data(new StockData(this)), m_ticker(ticker)
{
    setWindowTitle(tr("Stock Viewer"));
    resize(1180, 820);
    const int e = fontMetrics().height();

    // Search.
    m_search = new QLineEdit(ticker);
    m_search->setPlaceholderText(tr("Ticker: AAPL, MSFT, ^GSPC…"));
    m_search->setInputMethodHints(Qt::ImhPreferUppercase | Qt::ImhNoPredictiveText);
    auto go = new QPushButton(tr("Look up"));
    go->setDefault(true);
    m_range = new QComboBox;
    m_range->addItems(StockData::ranges());
    m_range->setCurrentIndex(3);
    auto bar = new QHBoxLayout;
    bar->addWidget(m_search, 1);
    bar->addWidget(go);
    bar->addWidget(m_range);

    // The quote.
    m_name = new QLabel;
    m_name->setObjectName(QStringLiteral("name"));
    m_name->setWordWrap(true);
    m_sub = new QLabel;
    m_sub->setObjectName(QStringLiteral("muted"));
    m_price = new QLabel;
    m_price->setObjectName(QStringLiteral("price"));
    m_change = new QLabel;
    m_change->setObjectName(QStringLiteral("change"));
    m_status = new QLabel;
    m_status->setObjectName(QStringLiteral("muted"));
    m_status->setWordWrap(true);
    auto priceRow = new QHBoxLayout;
    priceRow->addWidget(m_price);
    priceRow->addWidget(m_change, 0, Qt::AlignBottom);
    priceRow->addStretch();

    m_chartBox = new QGroupBox(tr("Closing price"));
    auto chartCol = new QVBoxLayout(m_chartBox);
    m_chart = new PriceChart;
    m_low = new QLabel;
    m_high = new QLabel;
    m_low->setObjectName(QStringLiteral("muted"));
    m_high->setObjectName(QStringLiteral("muted"));
    auto lh = new QHBoxLayout;
    lh->addWidget(m_low);
    lh->addStretch();
    lh->addWidget(m_high);
    chartCol->addWidget(m_chart, 1);
    chartCol->addLayout(lh);

    m_statsBox = new QGroupBox(tr("The day"));
    auto stats = new QFormLayout(m_statsBox);
    for (const QString &label : {tr("Open"), tr("Previous close"), tr("Day range"), tr("52-week range"), tr("Volume")}) {
        auto v = new QLabel;
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        stats->addRow(label, v);
        m_stats << v;
    }

    m_companyBox = new QGroupBox(tr("Company"));
    auto company = new QFormLayout(m_companyBox);
    company->setRowWrapPolicy(QFormLayout::WrapLongRows);
    for (const QString &label : {tr("Sector"), tr("Industry"), tr("Registered as"), tr("Address"), tr("Incorporated in"),
                                 tr("Fiscal year ends"), tr("Annual report")}) {
        auto v = new QLabel;
        v->setWordWrap(true);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        company->addRow(label, v);
        m_company << v;
    }
    m_yahoo = new QPushButton(tr("Yahoo Finance"));
    m_sec = new QPushButton(tr("SEC filings"));
    m_report = new QPushButton(tr("Annual report"));
    m_website = new QPushButton(tr("Website"));
    auto links = new QGridLayout;
    int i = 0;
    for (auto [button, key] : {std::pair{m_yahoo, "yahoo"}, {m_sec, "sec"}, {m_report, "report"}, {m_website, "website"}}) {
        links->addWidget(button, i / 2, i % 2);
        ++i;
        connect(button, &QPushButton::clicked, this, [this, key] { QDesktopServices::openUrl(QUrl(m_links.value(QLatin1String(key)).toString())); });
    }
    company->addRow(links);

    m_historyBox = new QGroupBox(tr("History"));
    auto historyCol = new QVBoxLayout(m_historyBox);
    m_history = new QTableWidget(0, 6);
    m_history->setHorizontalHeaderLabels({tr("Date"), tr("Open"), tr("High"), tr("Low"), tr("Close"), tr("Volume")});
    m_history->verticalHeader()->hide();
    m_history->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_history->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_history->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_history->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_history->setMinimumHeight(e * 14);
    touchScroll(m_history);
    historyCol->addWidget(m_history);

    // Everything scrolls together; the parts sit side by side when there's room.
    auto content = new QWidget;
    auto col = new QVBoxLayout(content);
    col->setContentsMargins(e, e, e, e);
    col->addLayout(bar);
    col->addWidget(m_status);
    col->addWidget(m_name);
    col->addWidget(m_sub);
    col->addLayout(priceRow);
    m_grid = new QGridLayout;
    m_grid->setSpacing(e * 0.8);
    col->addLayout(m_grid);
    col->addStretch(1);
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(content);
    touchScroll(scroll);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll);

    connect(go, &QPushButton::clicked, this, &Window::lookUp);
    connect(m_search, &QLineEdit::returnPressed, this, &Window::lookUp);
    connect(m_range, &QComboBox::currentIndexChanged, this, [this] { m_data->load(m_ticker, m_range->currentIndex()); });
    connect(m_data, &StockData::loaded, this, &Window::showData);
    connect(m_data, &StockData::failed, this, [this](const QString &, const QString &message) { m_status->setText(message); });
    connect(m_data, &StockData::busyChanged, this, [this] {
        if (m_data->busy())
            m_status->setText(tr("Looking up %1…").arg(m_ticker));
    });
    relayout();
    for (QLabel *l : m_stats + m_company)
        l->setText(QStringLiteral("–"));
    for (QPushButton *b : {m_yahoo, m_sec, m_report, m_website})
        b->setEnabled(false);
    m_data->load(m_ticker, m_range->currentIndex());
}

void Window::lookUp()
{
    const QString t = StockData::normalize(m_search->text());
    if (t.isEmpty()) {
        m_status->setText(tr("“%1” isn't a ticker.").arg(m_search->text().trimmed()));
        return;
    }
    m_ticker = t;
    m_search->setText(t);
    m_data->load(t, m_range->currentIndex());
}

void Window::showData(const QVariantMap &data)
{
    const QVariantMap q = data.value(QStringLiteral("quote")).toMap();
    const QVariantMap c = data.value(QStringLiteral("company")).toMap();
    const QVariantList bars = data.value(QStringLiteral("bars")).toList();
    m_links = data.value(QStringLiteral("links")).toMap();
    m_status->clear();
    auto d = [&q](const char *k) { return q.value(QLatin1String(k)).toDouble(); };
    m_name->setText(q.value(QStringLiteral("name")).toString());
    m_sub->setText(QStringList{q.value(QStringLiteral("symbol")).toString(), q.value(QStringLiteral("exchange")).toString(),
                               q.value(QStringLiteral("currency")).toString()}.join(QStringLiteral(" · ")));
    m_price->setText(number(d("price")));
    const bool up = d("change") >= 0;
    m_change->setText(QStringLiteral("%1%2 (%1%3%)").arg(up ? QStringLiteral("+") : QStringLiteral("−"), number(std::abs(d("change"))), number(std::abs(d("changePercent")))));
    m_change->setStyleSheet(QStringLiteral("color: %1").arg(up ? QStringLiteral("#16a34a") : QStringLiteral("#dc2626")));
    m_stats[0]->setText(number(d("open")));
    m_stats[1]->setText(number(d("previousClose")));
    m_stats[2]->setText(number(d("dayLow")) + QStringLiteral(" – ") + number(d("dayHigh")));
    m_stats[3]->setText(number(d("yearLow")) + QStringLiteral(" – ") + number(d("yearHigh")));
    m_stats[4]->setText(volume(d("volume")));

    QList<double> closes;
    for (const QVariant &b : bars)
        closes << b.toMap().value(QStringLiteral("close")).toDouble();
    m_chart->setBars(bars, closes.isEmpty() || closes.last() >= closes.first());
    m_chartBox->setTitle(tr("Closing price, %1").arg(m_range->currentText()));
    if (!closes.isEmpty()) {
        m_low->setText(tr("Low %1").arg(number(*std::min_element(closes.begin(), closes.end()))));
        m_high->setText(tr("High %1").arg(number(*std::max_element(closes.begin(), closes.end()))));
    }

    auto text = [&c](const char *k) {
        const QString v = c.value(QLatin1String(k)).toString();
        return v.isEmpty() ? QStringLiteral("–") : v;
    };
    m_company[0]->setText(text("sector"));
    m_company[1]->setText(text("industry"));
    m_company[2]->setText(c.value(QStringLiteral("secName")).toString().isEmpty() ? QStringLiteral("–")
                                                                                 : text("secName") + QStringLiteral(" (") + text("sic") + QLatin1Char(')'));
    m_company[3]->setText(text("address"));
    m_company[4]->setText(text("incorporated"));
    const QString fye = c.value(QStringLiteral("fiscalYearEnd")).toString();
    m_company[5]->setText(fye.size() == 4 ? en.toString(QDate(2000, fye.left(2).toInt(), fye.right(2).toInt()), QStringLiteral("d MMMM")) : text("fiscalYearEnd"));
    m_company[6]->setText(c.contains(QStringLiteral("reportForm")) ? text("reportForm") + tr(", filed ") + text("reportDate") : QStringLiteral("–"));
    m_yahoo->setEnabled(!m_links.value(QStringLiteral("yahoo")).toString().isEmpty());
    m_sec->setEnabled(!m_links.value(QStringLiteral("sec")).toString().isEmpty());
    m_report->setEnabled(!m_links.value(QStringLiteral("report")).toString().isEmpty());
    m_website->setEnabled(!m_links.value(QStringLiteral("website")).toString().isEmpty());

    // Newest first.
    m_history->setRowCount(bars.size());
    for (int r = 0; r < bars.size(); ++r) {
        const QVariantMap b = bars.at(bars.size() - 1 - r).toMap();
        const QStringList cells{en.toString(QDateTime::fromMSecsSinceEpoch(b.value(QStringLiteral("time")).toLongLong()).date(), QStringLiteral("d MMM yyyy")),
                                number(b.value(QStringLiteral("open")).toDouble()), number(b.value(QStringLiteral("high")).toDouble()),
                                number(b.value(QStringLiteral("low")).toDouble()), number(b.value(QStringLiteral("close")).toDouble()),
                                volume(b.value(QStringLiteral("volume")).toDouble())};
        for (int col = 0; col < 6; ++col) {
            auto item = new QTableWidgetItem(cells[col]);
            item->setTextAlignment(col ? Qt::AlignRight | Qt::AlignVCenter : Qt::AlignLeft | Qt::AlignVCenter);
            m_history->setItem(r, col, item);
        }
    }
    m_historyBox->setTitle(m_range->currentIndex() == 4 ? tr("Weekly history") : tr("Daily history"));
    setWindowTitle(tr("%1 · Stock Viewer").arg(q.value(QStringLiteral("symbol")).toString()));
}

void Window::resizeEvent(QResizeEvent *)
{
    relayout();
}

void Window::relayout()
{
    const int e = fontMetrics().height();
    const int columns = width() >= 56 * e ? 2 : 1;
    // On a phone the table drops High and Low.
    m_history->setColumnHidden(2, width() < 36 * e);
    m_history->setColumnHidden(3, width() < 36 * e);
    if (columns == m_columns)
        return;
    m_columns = columns;
    for (QWidget *w : {static_cast<QWidget *>(m_chartBox), static_cast<QWidget *>(m_statsBox), static_cast<QWidget *>(m_companyBox),
                       static_cast<QWidget *>(m_historyBox)})
        m_grid->removeWidget(w);
    if (columns == 2) {
        m_grid->addWidget(m_chartBox, 0, 0, 2, 1);
        m_grid->addWidget(m_statsBox, 0, 1);
        m_grid->addWidget(m_companyBox, 1, 1);
        m_grid->addWidget(m_historyBox, 2, 0, 1, 2);
        m_grid->setColumnStretch(0, 3);
        m_grid->setColumnStretch(1, 2);
    } else {
        m_grid->addWidget(m_chartBox, 0, 0);
        m_grid->addWidget(m_statsBox, 1, 0);
        m_grid->addWidget(m_companyBox, 2, 0);
        m_grid->addWidget(m_historyBox, 3, 0);
        m_grid->setColumnStretch(0, 1);
        m_grid->setColumnStretch(1, 0);
    }
}
