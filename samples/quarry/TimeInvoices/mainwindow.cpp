#include "mainwindow.h"

#include "pages.h"
#include "widgets.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Time & Invoices"));
    resize(1200, 800);
    const int e = em(this);

    m_dashboard = new DashboardPage;
    m_time = new TimePage;
    m_invoices = new InvoicesPage;
    m_clients = new ClientsPage;
    m_settings = new SettingsPage;
    m_stack = new QStackedWidget;
    for (QWidget *page : std::initializer_list<QWidget *>{m_dashboard, m_time, m_invoices, m_clients, m_settings})
        m_stack->addWidget(page);

    const QStringList names{tr("Dashboard"), tr("Time"), tr("Invoices"), tr("Clients"), tr("Settings")};
    m_sidebar = new QListWidget;
    m_sidebar->setObjectName(QStringLiteral("sidebar"));
    m_sidebar->addItems(names);
    m_sidebar->setFixedWidth(e * 11);
    m_sidebar->setFocusPolicy(Qt::NoFocus);
    for (int i = 0; i < m_sidebar->count(); ++i)
        m_sidebar->item(i)->setSizeHint(QSize(0, e * 2.4));
    auto brand = new QLabel(tr("Time & Invoices"));
    brand->setObjectName(QStringLiteral("brand"));
    auto side = new QWidget;
    side->setObjectName(QStringLiteral("side"));
    auto sideCol = new QVBoxLayout(side);
    sideCol->setContentsMargins(e * 0.5, e, e * 0.5, e);
    sideCol->addWidget(brand);
    sideCol->addWidget(m_sidebar, 1);

    m_tabs = new QTabBar;
    m_tabs->setObjectName(QStringLiteral("bottomTabs"));
    for (const QString &n : {tr("Home"), tr("Time"), tr("Invoices"), tr("Clients"), tr("Settings")})
        m_tabs->addTab(n);
    m_tabs->setExpanding(true);
    m_tabs->setDrawBase(false);

    auto central = new QWidget;
    auto row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    row->addWidget(side);
    row->addWidget(m_stack, 1);
    auto col = new QVBoxLayout(central);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(0);
    col->addLayout(row, 1);
    col->addWidget(m_tabs);
    setCentralWidget(central);

    connect(m_sidebar, &QListWidget::currentRowChanged, this, &MainWindow::showPage);
    connect(m_tabs, &QTabBar::currentChanged, this, &MainWindow::showPage);
    connect(m_time, &TimePage::changed, this, &MainWindow::refreshAll);
    connect(m_invoices, &InvoicesPage::changed, this, &MainWindow::refreshAll);
    connect(m_clients, &ClientsPage::changed, this, &MainWindow::refreshAll);
    connect(m_settings, &SettingsPage::changed, this, &MainWindow::refreshAll);
    connect(m_dashboard, &DashboardPage::openInvoice, this, &MainWindow::openInvoice);
    connect(m_dashboard, &DashboardPage::showTime, this, [this] { showPage(1); });
    refreshAll();
    showPage(0);
}

void MainWindow::showPage(int index)
{
    m_stack->setCurrentIndex(index);
    const QSignalBlocker a(m_sidebar), b(m_tabs);
    m_sidebar->setCurrentRow(index);
    m_tabs->setCurrentIndex(index);
}

void MainWindow::openInvoice(qint64 id)
{
    showPage(2);
    m_invoices->open(id);
}

void MainWindow::refreshAll()
{
    m_dashboard->refresh();
    m_time->refresh();
    m_invoices->refresh();
    m_clients->refresh();
    m_settings->refresh();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    const bool wide = width() >= 46 * em(this);
    m_sidebar->parentWidget()->setVisible(wide);
    m_tabs->setVisible(!wide);
}
