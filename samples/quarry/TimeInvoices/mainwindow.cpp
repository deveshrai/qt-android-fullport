#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "widgets.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    // The five pages are in the form, as promoted widgets. A stack is as wide as its widest
    // page's minimum: their size policy lets each fit the window on its own (each lays itself
    // out for a phone), so one page can't widen the others.
    ui->setupUi(this);
    const int e = em(this);
    ui->sideColumn->setContentsMargins(e * 0.5, e, e * 0.5, e);
    ui->sidebar->setFixedWidth(e * 11);
    for (int i = 0; i < ui->sidebar->count(); ++i)
        ui->sidebar->item(i)->setSizeHint(QSize(0, e * 2.4));

    ui->tabs->setAccent(QColor(0x4f, 0x46, 0xe5));
    ui->tabs->addPage(QStringLiteral("🏠"), tr("Home"));
    ui->tabs->addPage(QStringLiteral("⏱️"), tr("Time"));
    ui->tabs->addPage(QStringLiteral("🧾"), tr("Invoices"));
    ui->tabs->addPage(QStringLiteral("👥"), tr("Clients"));
    ui->tabs->addPage(QStringLiteral("⚙️"), tr("Settings"));

    connect(ui->sidebar, &QListWidget::currentRowChanged, this, &MainWindow::showPage);
    connect(ui->tabs, &NavBar::picked, this, &MainWindow::showPage);
    connect(ui->time, &TimePage::changed, this, &MainWindow::refreshAll);
    connect(ui->invoices, &InvoicesPage::changed, this, &MainWindow::refreshAll);
    connect(ui->clients, &ClientsPage::changed, this, &MainWindow::refreshAll);
    connect(ui->settings, &SettingsPage::changed, this, &MainWindow::refreshAll);
    connect(ui->dashboard, &DashboardPage::openInvoice, this, &MainWindow::openInvoice);
    connect(ui->dashboard, &DashboardPage::showTime, this, [this] { showPage(1); });
    refreshAll();
    showPage(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(int index)
{
    ui->stack->setCurrentIndex(index);
    const QSignalBlocker a(ui->sidebar), b(ui->tabs);
    ui->sidebar->setCurrentRow(index);
    ui->tabs->setCurrent(index);
}

void MainWindow::openInvoice(qint64 id)
{
    showPage(2);
    ui->invoices->open(id);
}

void MainWindow::refreshAll()
{
    ui->dashboard->refresh();
    ui->time->refresh();
    ui->invoices->refresh();
    ui->clients->refresh();
    ui->settings->refresh();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    const bool wide = width() >= 42 * em(this); // an unfolded Fold or a tablet: ~49 em on Android
    ui->side->setVisible(wide);
    ui->tabs->setVisible(!wide);
}
