#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "pricechart.h"
#include "stockdata.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QHeaderView>
#include <QLocale>
#include <QScroller>
#include <QUrl>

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

MainWindow::MainWindow(const QString &ticker, QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), m_data(new StockData(this)), m_ticker(ticker)
{
    ui->setupUi(this);
    // Sizes in the font's height, which differs from system to system.
    const int e = fontMetrics().height();
    ui->column->setContentsMargins(e, e, e, e);
    ui->grid->setSpacing(e * 0.8);
    ui->history->setMinimumHeight(e * 14);
    ui->history->verticalHeader()->hide();
    ui->history->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->priceRow->setAlignment(ui->change, Qt::AlignBottom);
    ui->search->setText(ticker);
    ui->range->addItems(StockData::ranges());
    ui->range->setCurrentIndex(3);
    touchScroll(ui->history);
    touchScroll(ui->scroll);

    for (const auto &[button, key] : {std::pair{ui->yahoo, "yahoo"}, {ui->sec, "sec"}, {ui->report, "report"}, {ui->website, "website"}})
        connect(button, &QPushButton::clicked, this, [this, key = key] { QDesktopServices::openUrl(QUrl(m_links.value(QLatin1String(key)).toString())); });
    connect(ui->lookUp, &QPushButton::clicked, this, &MainWindow::lookUp);
    connect(ui->search, &QLineEdit::returnPressed, this, &MainWindow::lookUp);
    connect(ui->range, &QComboBox::currentIndexChanged, this, [this] { m_data->load(m_ticker, ui->range->currentIndex()); });
    connect(m_data, &StockData::loaded, this, &MainWindow::showData);
    connect(m_data, &StockData::failed, this, [this](const QString &, const QString &message) { ui->status->setText(message); });
    connect(m_data, &StockData::busyChanged, this, [this] {
        if (m_data->busy())
            ui->status->setText(tr("Looking up %1…").arg(m_ticker));
    });
    relayout();
    m_data->load(m_ticker, ui->range->currentIndex());
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::lookUp()
{
    const QString t = StockData::normalize(ui->search->text());
    if (t.isEmpty()) {
        ui->status->setText(tr("“%1” isn't a ticker.").arg(ui->search->text().trimmed()));
        return;
    }
    m_ticker = t;
    ui->search->setText(t);
    m_data->load(t, ui->range->currentIndex());
}

void MainWindow::showData(const QVariantMap &data)
{
    const QVariantMap q = data.value(QStringLiteral("quote")).toMap();
    const QVariantMap c = data.value(QStringLiteral("company")).toMap();
    const QVariantList bars = data.value(QStringLiteral("bars")).toList();
    m_links = data.value(QStringLiteral("links")).toMap();
    ui->status->clear();
    auto d = [&q](const char *k) { return q.value(QLatin1String(k)).toDouble(); };
    ui->name->setText(q.value(QStringLiteral("name")).toString());
    ui->sub->setText(QStringList{q.value(QStringLiteral("symbol")).toString(), q.value(QStringLiteral("exchange")).toString(),
                               q.value(QStringLiteral("currency")).toString()}.join(QStringLiteral(" · ")));
    ui->price->setText(number(d("price")));
    const bool up = d("change") >= 0;
    ui->change->setText(QStringLiteral("%1%2 (%1%3%)").arg(up ? QStringLiteral("+") : QStringLiteral("−"), number(std::abs(d("change"))), number(std::abs(d("changePercent")))));
    ui->change->setStyleSheet(QStringLiteral("color: %1").arg(up ? QStringLiteral("#16a34a") : QStringLiteral("#dc2626")));
    ui->open->setText(number(d("open")));
    ui->previousClose->setText(number(d("previousClose")));
    ui->dayRange->setText(number(d("dayLow")) + QStringLiteral(" – ") + number(d("dayHigh")));
    ui->yearRange->setText(number(d("yearLow")) + QStringLiteral(" – ") + number(d("yearHigh")));
    ui->volume->setText(volume(d("volume")));

    QList<double> closes;
    for (const QVariant &b : bars)
        closes << b.toMap().value(QStringLiteral("close")).toDouble();
    ui->chart->setBars(bars, closes.isEmpty() || closes.last() >= closes.first());
    ui->chartBox->setTitle(tr("Closing price, %1").arg(ui->range->currentText()));
    if (!closes.isEmpty()) {
        ui->low->setText(tr("Low %1").arg(number(*std::min_element(closes.begin(), closes.end()))));
        ui->high->setText(tr("High %1").arg(number(*std::max_element(closes.begin(), closes.end()))));
    }

    auto text = [&c](const char *k) {
        const QString v = c.value(QLatin1String(k)).toString();
        return v.isEmpty() ? QStringLiteral("–") : v;
    };
    ui->sector->setText(text("sector"));
    ui->industry->setText(text("industry"));
    ui->registeredAs->setText(c.value(QStringLiteral("secName")).toString().isEmpty() ? QStringLiteral("–")
                                                                                 : text("secName") + QStringLiteral(" (") + text("sic") + QLatin1Char(')'));
    ui->address->setText(text("address"));
    ui->incorporatedIn->setText(text("incorporated"));
    const QString fye = c.value(QStringLiteral("fiscalYearEnd")).toString();
    ui->fiscalYearEnd->setText(fye.size() == 4 ? en.toString(QDate(2000, fye.left(2).toInt(), fye.right(2).toInt()), QStringLiteral("d MMMM")) : text("fiscalYearEnd"));
    ui->annualReport->setText(c.contains(QStringLiteral("reportForm")) ? text("reportForm") + tr(", filed ") + text("reportDate") : QStringLiteral("–"));
    ui->yahoo->setEnabled(!m_links.value(QStringLiteral("yahoo")).toString().isEmpty());
    ui->sec->setEnabled(!m_links.value(QStringLiteral("sec")).toString().isEmpty());
    ui->report->setEnabled(!m_links.value(QStringLiteral("report")).toString().isEmpty());
    ui->website->setEnabled(!m_links.value(QStringLiteral("website")).toString().isEmpty());

    // Newest first.
    ui->history->setRowCount(bars.size());
    for (int r = 0; r < bars.size(); ++r) {
        const QVariantMap b = bars.at(bars.size() - 1 - r).toMap();
        const QStringList cells{en.toString(QDateTime::fromMSecsSinceEpoch(b.value(QStringLiteral("time")).toLongLong()).date(), QStringLiteral("d MMM yyyy")),
                                number(b.value(QStringLiteral("open")).toDouble()), number(b.value(QStringLiteral("high")).toDouble()),
                                number(b.value(QStringLiteral("low")).toDouble()), number(b.value(QStringLiteral("close")).toDouble()),
                                volume(b.value(QStringLiteral("volume")).toDouble())};
        for (int col = 0; col < 6; ++col) {
            auto item = new QTableWidgetItem(cells[col]);
            item->setTextAlignment(col ? Qt::AlignRight | Qt::AlignVCenter : Qt::AlignLeft | Qt::AlignVCenter);
            ui->history->setItem(r, col, item);
        }
    }
    ui->historyBox->setTitle(ui->range->currentIndex() == 4 ? tr("Weekly history") : tr("Daily history"));
    setWindowTitle(tr("%1 · Stock Viewer").arg(q.value(QStringLiteral("symbol")).toString()));
}

void MainWindow::resizeEvent(QResizeEvent *)
{
    relayout();
}

void MainWindow::relayout()
{
    const int e = fontMetrics().height();
    const int columns = width() >= 56 * e ? 2 : 1;
    // On a phone the table drops High and Low.
    ui->history->setColumnHidden(2, width() < 36 * e);
    ui->history->setColumnHidden(3, width() < 36 * e);
    if (columns == m_columns)
        return;
    m_columns = columns;
    for (QWidget *w : {static_cast<QWidget *>(ui->chartBox), static_cast<QWidget *>(ui->statsBox), static_cast<QWidget *>(ui->companyBox),
                       static_cast<QWidget *>(ui->historyBox)})
        ui->grid->removeWidget(w);
    if (columns == 2) {
        ui->grid->addWidget(ui->chartBox, 0, 0, 2, 1);
        ui->grid->addWidget(ui->statsBox, 0, 1);
        ui->grid->addWidget(ui->companyBox, 1, 1);
        ui->grid->addWidget(ui->historyBox, 2, 0, 1, 2);
        ui->grid->setColumnStretch(0, 3);
        ui->grid->setColumnStretch(1, 2);
    } else {
        ui->grid->addWidget(ui->chartBox, 0, 0);
        ui->grid->addWidget(ui->statsBox, 1, 0);
        ui->grid->addWidget(ui->companyBox, 2, 0);
        ui->grid->addWidget(ui->historyBox, 3, 0);
        ui->grid->setColumnStretch(0, 1);
        ui->grid->setColumnStretch(1, 0);
    }
}
