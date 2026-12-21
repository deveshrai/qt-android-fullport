#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "money.h"
#include "store.h"
#include "transactiondialog.h"

#include <QDir>
#include <QGridLayout>
#include <QHeaderView>
#include <QResizeEvent>
#include <QInputDialog>
#include <QLocale>
#include <QProgressBar>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QStandardPaths>
#include <QStatusBar>
#include <QHash>

static QString monthName(const QDate &d)
{
    return QLocale().standaloneMonthName(d.month()) + QLatin1Char(' ') + QString::number(d.year());
}

// A stat tile: a small title, the amount, and how it compares with the month before.
static QString tile(const QString &title, const QString &value, const QString &delta,
                    bool good, bool narrow)
{
    return QStringLiteral("<div style='color:#64748b'>%1</div>"
                          "<div style='font-size:%5pt;font-weight:600'>%2</div>"
                          "<div style='color:%3'>%4</div>")
        .arg(title, value, good ? QStringLiteral("#16a34a") : QStringLiteral("#dc2626"), delta,
             QString::number(narrow ? 15 : 22));
}

static void setupTable(QTableWidget *t, const QStringList &headers)
{
    t->setColumnCount(headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->horizontalHeader()->setStretchLastSection(true);
    t->setShowGrid(false);
    t->setAlternatingRowColors(true);
}

static QTableWidgetItem *cell(const QString &text, Qt::Alignment align = Qt::AlignLeft)
{
    auto item = new QTableWidgetItem(text);
    item->setTextAlignment(align | Qt::AlignVCenter);
    return item;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_month(QDate::currentDate())
{
    ui->setupUi(this);
    setStyleSheet(QStringLiteral(
        "QWidget { color: #0f172a; }"
        "QMainWindow, QStackedWidget > QWidget { background: #f8fafc; }"
        "QListWidget#nav { background: #0f172a; color: #cbd5e1; padding-top: 16px; outline: 0; }"
        "QListWidget#nav::item { padding: 12px 18px; border-radius: 8px; margin: 2px 10px; }"
        "QListWidget#nav::item:selected { background: #1e293b; color: white; }"
        "QLabel#incomeTile, QLabel#spendingTile, QLabel#netTile, QLabel#rateTile {"
        "  background: white; border: 1px solid #e2e8f0; border-radius: 12px; padding: 14px; }"
        "QLabel#monthLabel, QLabel#reportTitle { font-size: 18pt; font-weight: 600; }"
        "QGroupBox { background: white; border: 1px solid #e2e8f0; border-radius: 12px;"
        "  margin-top: 14px; padding: 10px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }"
        "QTableWidget, QTableView { background: white; alternate-background-color: #f1f5f9;"
        "  border: none; color: #0f172a; }"
        "QPushButton { background: #4f46e5; color: white; border-radius: 8px; padding: 8px 14px; }"
        "QPushButton:pressed { background: #4338ca; }"));

    // The wide layout's minimum width must not stop the window getting narrow enough to
    // switch to the narrow one (resizeEvent picks the layout).
    layout()->setSizeConstraint(QLayout::SetNoConstraint);

    ui->pages->setCurrentIndex(0);
    ui->nav->setCurrentRow(0);
    connect(ui->nav, &QListWidget::currentRowChanged, this, [this](int row) {
        ui->pages->setCurrentIndex(row);
        refresh();
    });
    connect(ui->prevMonth, &QToolButton::clicked, this, [this] {
        m_month = m_month.addMonths(-1);
        refresh();
    });
    connect(ui->nextMonth, &QToolButton::clicked, this, [this] {
        m_month = m_month.addMonths(1);
        refresh();
    });

    // Dashboard tables.
    setupTable(ui->latestTable, {tr("Date"), tr("Payee"), tr("Category"), tr("Amount")});
    setupTable(ui->budgetTable, {tr("Category"), tr("Spent"), tr("Limit"), tr("Forecast")});
    connect(ui->budgetTable, &QTableWidget::cellDoubleClicked, this, [this](int row) {
        const int id = ui->budgetTable->item(row, 0)->data(Qt::UserRole).toInt();
        const Store::Category c = Store::category(id);
        bool ok = false;
        const double limit = QInputDialog::getDouble(this, tr("Budget"),
                                                     tr("Monthly limit for %1 (0 for none):").arg(c.name),
                                                     double(c.budget) / 100.0, 0, 1e7, 2, &ok);
        if (ok) {
            Store::setBudget(id, qRound64(limit * 100));
            refresh();
        }
    });
    connect(ui->quickAddButton, &QPushButton::clicked, this, [this] { editTransaction(0); });

    // Transactions.
    ui->typeCombo->addItems({tr("All types"), tr("Expenses"), tr("Income")});
    ui->categoryCombo->addItem(tr("All categories"), 0);
    for (const Store::Category &c : Store::categories())
        ui->categoryCombo->addItem(c.name, c.id);
    m_txModel = new QSqlQueryModel(this);
    ui->txView->setModel(m_txModel);
    ui->txView->verticalHeader()->hide();
    ui->txView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->txView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->txView->setAlternatingRowColors(true);
    ui->txView->setShowGrid(false);
    ui->txView->horizontalHeader()->setStretchLastSection(true);
    connect(ui->searchEdit, &QLineEdit::textChanged, this, &MainWindow::refreshTransactions);
    connect(ui->typeCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refreshTransactions);
    connect(ui->categoryCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refreshTransactions);
    connect(ui->addButton, &QPushButton::clicked, this, [this] { editTransaction(0); });
    connect(ui->editButton, &QPushButton::clicked, this, [this] {
        if (const int id = selectedTransaction())
            editTransaction(id);
    });
    connect(ui->txView, &QTableView::doubleClicked, this, [this] {
        if (const int id = selectedTransaction())
            editTransaction(id);
    });
    connect(ui->deleteButton, &QPushButton::clicked, this, [this] {
        if (const int id = selectedTransaction()) {
            Store::deleteTx(id);
            toast(tr("Transaction deleted."));
            refresh();
        }
    });

    // Recurring.
    setupTable(ui->rulesTable, {tr("Payee"), tr("Category"), tr("Amount"), tr("Next"), tr("Status")});
    connect(ui->postDueButton, &QPushButton::clicked, this, [this] {
        const int n = Store::postDueRules(QDate::currentDate());
        toast(n ? tr("Posted %n transaction(s).", nullptr, n) : tr("Nothing is due."));
        refresh();
    });
    connect(ui->toggleRuleButton, &QPushButton::clicked, this, [this] {
        const int row = ui->rulesTable->currentRow();
        if (row < 0)
            return;
        const int id = ui->rulesTable->item(row, 0)->data(Qt::UserRole).toInt();
        const bool active = ui->rulesTable->item(row, 4)->text() == tr("Paused");
        Store::setRuleActive(id, active);
        refresh();
    });
    connect(ui->deleteRuleButton, &QPushButton::clicked, this, [this] {
        if (const int id = selectedRule()) {
            Store::deleteRule(id);
            refresh();
        }
    });

    // Reports.
    setupTable(ui->reportTable, {tr("Category"), tr("Spent"), tr("Share"), tr("3-month average")});
    connect(ui->exportButton, &QPushButton::clicked, this, [this] {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                            + QStringLiteral("/exports");
        QDir().mkpath(dir);
        const QString path = dir + m_month.toString(QStringLiteral("/'expenses-'yyyy-MM'.csv'"));
        const QString error = Store::exportCsv(m_month, path);
        toast(error.isEmpty() ? tr("Saved %1").arg(QDir::toNativeSeparators(path)) : error);
    });

    // Settings. Deleting needs a second press within four seconds (no dialog).
    ui->dataPathLabel->setText(
        tr("Your data is stored on this device in %1")
            .arg(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));
    m_deleteArm.setSingleShot(true);
    m_deleteArm.setInterval(4000);
    connect(&m_deleteArm, &QTimer::timeout, this,
            [this] { ui->deleteAllButton->setText(tr("Delete all data")); });
    connect(ui->deleteAllButton, &QPushButton::clicked, this, [this] {
        if (!m_deleteArm.isActive()) {
            ui->deleteAllButton->setText(tr("Press again to delete everything"));
            m_deleteArm.start();
            return;
        }
        m_deleteArm.stop();
        ui->deleteAllButton->setText(tr("Delete all data"));
        Store::deleteAll();
        toast(tr("All transactions, rules and budgets deleted."));
        refresh();
    });
    connect(ui->loadSampleButton, &QPushButton::clicked, this, [this] {
        Store::deleteAll();
        const int n = Store::loadSample(QDate::currentDate());
        toast(tr("Loaded %1 sample transactions.").arg(n));
        refresh();
    });

    refresh();
}

// Below this width (a phone, or a foldable folded) the sidebar becomes a row of tabs and
// the dashboard stacks into one scrolling column.
static constexpr int kNarrowWidth = 760;

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    const int width = event->size().width();
    const bool wasNarrow = m_layoutMode == 1;
    applyLayout(width < kNarrowWidth);
    if (m_layoutMode == 1)
        ui->nav->setGridSize(QSize((width - 4) / ui->nav->count(), ui->nav->height() - 4));
    if (wasNarrow != (m_layoutMode == 1))
        refresh();
    // Stat tiles: four in a row when there's room for the amounts, else two by two.
    const bool twoByTwo = width < 1100;
    if (m_tilesMode != int(twoByTwo)) {
        m_tilesMode = int(twoByTwo);
        QLabel *tiles[] = {ui->incomeTile, ui->spendingTile, ui->netTile, ui->rateTile};
        for (int i = 0; i < 4; ++i) {
            ui->tilesGrid->removeWidget(tiles[i]);
            ui->tilesGrid->addWidget(tiles[i], twoByTwo ? i / 2 : 0, twoByTwo ? i % 2 : i);
        }
    }
}

void MainWindow::applyLayout(bool narrow)
{
    if (m_layoutMode == int(narrow))
        return;
    m_layoutMode = int(narrow);

    // Navigation: a sidebar, or a strip of tabs across the top.
    ui->rootLayout->setDirection(narrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    ui->nav->setFlow(narrow ? QListView::LeftToRight : QListView::TopToBottom);
    ui->nav->setWrapping(false);
    ui->nav->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->nav->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    static const char *const wideNames[] = {"Dashboard", "Transactions", "Recurring", "Reports", "Settings"};
    static const char *const narrowNames[] = {"Home", "Activity", "Repeats", "Reports", "Settings"};
    for (int i = 0; i < ui->nav->count(); ++i)
        ui->nav->item(i)->setText(tr(narrow ? narrowNames[i] : wideNames[i]));
    ui->dashboardLayout->setContentsMargins(narrow ? QMargins(8, 8, 8, 8) : QMargins(11, 11, 11, 11));
    ui->tilesGrid->setSpacing(narrow ? 8 : 14);
    ui->chartsRow->setSpacing(narrow ? 8 : 14);
    ui->listsRow->setSpacing(narrow ? 8 : 14);
    if (narrow) {
        const int h = ui->nav->sizeHintForRow(0) + 8;
        ui->nav->setMinimumSize(0, h);
        ui->nav->setMaximumSize(QWIDGETSIZE_MAX, h);
        // Five tabs sharing the width.
        ui->nav->setStyleSheet(QStringLiteral("QListWidget#nav { padding: 0; }"
                                              "QListWidget#nav::item { padding: 8px 0; margin: 2px; }"));
        for (int i = 0; i < ui->nav->count(); ++i)
            ui->nav->item(i)->setTextAlignment(Qt::AlignCenter);
        ui->nav->setUniformItemSizes(true);
    } else {
        ui->nav->setMinimumSize(200, 0);
        ui->nav->setMaximumSize(200, QWIDGETSIZE_MAX);
        ui->nav->setStyleSheet({});
        ui->nav->setGridSize({});
        for (int i = 0; i < ui->nav->count(); ++i)
            ui->nav->item(i)->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }

    // Charts and lists: side by side, or one under the other.
    const auto dir = narrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    ui->chartsRow->setDirection(dir);
    ui->listsRow->setDirection(dir);
    ui->monthRow->setSpacing(narrow ? 4 : 6);
    ui->quickAddButton->setText(narrow ? tr("Add") : tr("Add transaction"));

    // Transactions: the search box gets its own row; tags and notes columns hide.
    QWidget *filters[] = {ui->typeCombo, ui->categoryCombo, ui->addButton, ui->editButton,
                          ui->deleteButton};
    for (QComboBox *c : {ui->typeCombo, ui->categoryCombo}) {
        c->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        c->setMinimumContentsLength(6);
    }
    ui->filterGrid->removeWidget(ui->searchEdit);
    for (QWidget *w : filters)
        ui->filterGrid->removeWidget(w);
    if (narrow) { // search / type, category / add, edit, delete
        ui->filterGrid->addWidget(ui->searchEdit, 0, 0, 1, 6);
        ui->filterGrid->addWidget(filters[0], 1, 0, 1, 3);
        ui->filterGrid->addWidget(filters[1], 1, 3, 1, 3);
        for (int i = 2; i < 5; ++i)
            ui->filterGrid->addWidget(filters[i], 2, (i - 2) * 2, 1, 2);
    } else {
        ui->filterGrid->addWidget(ui->searchEdit, 0, 0);
        for (int i = 0; i < 5; ++i)
            ui->filterGrid->addWidget(filters[i], 0, i + 1);
    }
    for (int c = 0; c < 6; ++c)
        ui->filterGrid->setColumnStretch(c, narrow || c == 0 ? 1 : 0);
    ui->addButton->setText(narrow ? tr("Add") : tr("Add…"));
    ui->editButton->setText(narrow ? tr("Edit") : tr("Edit…"));
    if (m_txModel->columnCount() > 6) {
        ui->txView->setColumnHidden(2, narrow);
        ui->txView->setColumnHidden(5, narrow);
        ui->txView->setColumnHidden(6, narrow);
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::toast(const QString &text)
{
    statusBar()->showMessage(text, 5000);
}

void MainWindow::refresh()
{
    ui->monthLabel->setText(monthName(m_month));
    switch (ui->pages->currentIndex()) {
    case 0: refreshDashboard(); break;
    case 1: refreshTransactions(); break;
    case 2: refreshRecurring(); break;
    case 3: refreshReport(); break;
    default: break;
    }
}

void MainWindow::refreshDashboard()
{
    const QDate prev = m_month.addMonths(-1);
    const qint64 in = Store::income(m_month), out = Store::spending(m_month);
    const qint64 inPrev = Store::income(prev), outPrev = Store::spending(prev);
    auto delta = [](qint64 now, qint64 before) {
        if (before == 0)
            return QStringLiteral("–");
        const double pct = 100.0 * double(now - before) / double(before);
        return QStringLiteral("%1%2% vs last month").arg(pct >= 0 ? "+" : "").arg(pct, 0, 'f', 1);
    };
    const double rate = in > 0 ? 100.0 * double(in - out) / double(in) : 0.0;
    const double ratePrev = inPrev > 0 ? 100.0 * double(inPrev - outPrev) / double(inPrev) : 0.0;
    ui->incomeTile->setText(tile(tr("Income"), Money::format(in), delta(in, inPrev), in >= inPrev, m_layoutMode == 1));
    ui->spendingTile->setText(tile(tr("Spending"), Money::format(out), delta(out, outPrev), out <= outPrev, m_layoutMode == 1));
    ui->netTile->setText(tile(tr("Net"), Money::signedFormat(in - out),
                              tr("last month %1").arg(Money::signedFormat(inPrev - outPrev)),
                              in - out >= 0, m_layoutMode == 1));
    ui->rateTile->setText(tile(tr("Savings rate"), QStringLiteral("%1%").arg(rate, 0, 'f', 1),
                               tr("last month %1%").arg(ratePrev, 0, 'f', 1), rate >= ratePrev, m_layoutMode == 1));

    QList<FlowChart::Month> months;
    for (int i = 5; i >= 0; --i) {
        const QDate m = m_month.addMonths(-i);
        months.append({QLocale().standaloneMonthName(m.month(), QLocale::ShortFormat),
                       Store::income(m), Store::spending(m)});
    }
    ui->flowChart->setMonths(months);

    QList<DonutChart::Slice> slices;
    QString legend;
    for (const Store::CategoryTotal &t : Store::spendingByCategory(m_month)) {
        slices.append({t.category.color, t.spent, t.category.name});
        legend += QStringLiteral("<div><span style='color:%1'>●</span> %2 <b>%3</b></div>")
                      .arg(t.category.color.name(), t.category.name, Money::shortFormat(t.spent));
    }
    ui->donutChart->setSlices(slices, Money::shortFormat(out));
    ui->legendLabel->setText(legend);

    QSqlQuery q;
    q.prepare("SELECT t.date, t.payee, c.name, t.kind, t.amount, t.currency FROM transactions t "
              "JOIN categories c ON c.id = t.category_id ORDER BY t.date DESC, t.id DESC LIMIT 8");
    q.exec();
    ui->latestTable->setRowCount(0);
    while (q.next()) {
        const int row = ui->latestTable->rowCount();
        ui->latestTable->insertRow(row);
        const qint64 cents = q.value(4).toLongLong();
        const bool income = q.value(3).toString() == QLatin1String("income");
        ui->latestTable->setItem(row, 0, cell(q.value(0).toString()));
        ui->latestTable->setItem(row, 1, cell(q.value(1).toString()));
        ui->latestTable->setItem(row, 2, cell(q.value(2).toString()));
        auto amount = cell(Money::signedFormat(income ? cents : -cents, q.value(5).toString()),
                           Qt::AlignRight);
        amount->setForeground(income ? QColor(0x16, 0xa3, 0x4a) : QColor(0x0f, 0x17, 0x2a));
        ui->latestTable->setItem(row, 3, amount);
    }
    ui->latestTable->resizeColumnsToContents();

    // Budgets: the forecast adds the usual spending for the rest of the month (the average of
    // the three before) and the recurring payments still due to what has been spent.
    const QDate today = QDate::currentDate();
    const bool current = m_month.year() == today.year() && m_month.month() == today.month();
    const double left = current ? double(m_month.daysInMonth() - today.day()) / m_month.daysInMonth() : 0.0;
    const QDate monthEnd(m_month.year(), m_month.month(), m_month.daysInMonth());
    QHash<int, qint64> spent;
    for (const Store::CategoryTotal &t : Store::spendingByCategory(m_month))
        spent.insert(t.category.id, t.spent);
    ui->budgetTable->setRowCount(0);
    for (const Store::Category &c : Store::categories()) {
        if (c.budget <= 0)
            continue;
        const qint64 s = spent.value(c.id);
        qint64 forecast = s;
        if (current)
            forecast += qint64(double(Store::averageSpending(c.id, m_month, 3)) * left)
                        + Store::dueRuleSpending(c.id, today.addDays(1), monthEnd);
        const int row = ui->budgetTable->rowCount();
        ui->budgetTable->insertRow(row);
        auto name = cell(c.name);
        name->setData(Qt::UserRole, c.id);
        ui->budgetTable->setItem(row, 0, name);
        ui->budgetTable->setItem(row, 1, cell(Money::format(s), Qt::AlignRight));
        ui->budgetTable->setItem(row, 2, cell(Money::format(c.budget), Qt::AlignRight));
        auto bar = new QProgressBar;
        bar->setRange(0, 100);
        bar->setValue(int(qMin<qint64>(100, forecast * 100 / c.budget)));
        bar->setFormat(Money::shortFormat(forecast));
        bar->setStyleSheet(QStringLiteral("QProgressBar { border: none; background: #e2e8f0; "
                                          "border-radius: 6px; text-align: center; }"
                                          "QProgressBar::chunk { background: %1; border-radius: 6px; }")
                               .arg(forecast > c.budget ? "#ef4444" : c.color.name()));
        ui->budgetTable->setCellWidget(row, 3, bar);
    }
    ui->budgetTable->resizeColumnsToContents();
}

void MainWindow::refreshTransactions()
{
    QString sql = QStringLiteral(
        "SELECT t.id, t.date AS Date, c.name AS Category, t.payee AS Payee, "
        "(CASE t.kind WHEN 'income' THEN '+' ELSE '-' END) || printf('%.2f', t.amount / 100.0) "
        "|| ' ' || t.currency AS Amount, t.tags AS Tags, t.note AS Note "
        "FROM transactions t JOIN categories c ON c.id = t.category_id WHERE 1");
    QVariantList args;
    const QString search = ui->searchEdit->text().trimmed();
    if (!search.isEmpty()) {
        sql += QStringLiteral(" AND (t.payee LIKE ? OR t.note LIKE ? OR t.tags LIKE ?)");
        const QString like = QLatin1Char('%') + search + QLatin1Char('%');
        args << like << like << like;
    }
    if (ui->typeCombo->currentIndex() == 1)
        sql += QStringLiteral(" AND t.kind = 'expense'");
    else if (ui->typeCombo->currentIndex() == 2)
        sql += QStringLiteral(" AND t.kind = 'income'");
    if (const int cat = ui->categoryCombo->currentData().toInt()) {
        sql += QStringLiteral(" AND t.category_id = ?");
        args << cat;
    }
    sql += QStringLiteral(" ORDER BY t.date DESC, t.id DESC");
    QSqlQuery q;
    q.prepare(sql);
    for (const QVariant &a : std::as_const(args))
        q.addBindValue(a);
    q.exec();
    m_txModel->setQuery(std::move(q));
    ui->txView->hideColumn(0);
    ui->txView->setColumnHidden(2, m_layoutMode == 1);
    ui->txView->setColumnHidden(5, m_layoutMode == 1);
    ui->txView->setColumnHidden(6, m_layoutMode == 1);
    ui->txView->resizeColumnsToContents();
}

void MainWindow::refreshRecurring()
{
    ui->rulesTable->setRowCount(0);
    for (const Store::Rule &r : Store::rules()) {
        const int row = ui->rulesTable->rowCount();
        ui->rulesTable->insertRow(row);
        auto payee = cell(r.payee);
        payee->setData(Qt::UserRole, r.id);
        ui->rulesTable->setItem(row, 0, payee);
        ui->rulesTable->setItem(row, 1, cell(Store::category(r.category).name));
        ui->rulesTable->setItem(row, 2, cell(Money::signedFormat(r.income ? r.amount : -r.amount,
                                                                 r.currency), Qt::AlignRight));
        ui->rulesTable->setItem(row, 3, cell(QLocale().toString(r.next, QLocale::ShortFormat)));
        ui->rulesTable->setItem(row, 4, cell(r.active ? tr("Active") : tr("Paused")));
    }
    ui->rulesTable->resizeColumnsToContents();
}

void MainWindow::refreshReport()
{
    ui->reportTitle->setText(tr("Spending in %1").arg(monthName(m_month)));
    const QList<Store::CategoryTotal> totals = Store::spendingByCategory(m_month);
    qint64 all = 0;
    for (const Store::CategoryTotal &t : totals)
        all += t.spent;
    ui->reportTable->setRowCount(0);
    for (const Store::CategoryTotal &t : totals) {
        const int row = ui->reportTable->rowCount();
        ui->reportTable->insertRow(row);
        ui->reportTable->setItem(row, 0, cell(t.category.name));
        ui->reportTable->setItem(row, 1, cell(Money::format(t.spent), Qt::AlignRight));
        ui->reportTable->setItem(row, 2, cell(QStringLiteral("%1%").arg(all ? 100.0 * t.spent / all : 0, 0, 'f', 1),
                                              Qt::AlignRight));
        ui->reportTable->setItem(row, 3, cell(Money::format(Store::averageSpending(t.category.id, m_month, 3)),
                                              Qt::AlignRight));
    }
    ui->reportTable->resizeColumnsToContents();
}

int MainWindow::selectedTransaction() const
{
    const QModelIndexList rows = ui->txView->selectionModel()->selectedRows();
    return rows.isEmpty() ? 0 : m_txModel->data(m_txModel->index(rows.first().row(), 0)).toInt();
}

int MainWindow::selectedRule() const
{
    const int row = ui->rulesTable->currentRow();
    return row < 0 ? 0 : ui->rulesTable->item(row, 0)->data(Qt::UserRole).toInt();
}

void MainWindow::editTransaction(int id)
{
    Store::Tx tx = id ? Store::tx(id) : Store::Tx{};
    if (!id)
        tx.date = QDate::currentDate();
    TransactionDialog dialog(tx, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    Store::saveTx(dialog.transaction());
    toast(id ? tr("Transaction updated.") : tr("Transaction added."));
    refresh();
}
