#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "alertspage.h"
#include "dashboardpage.h"
#include "explorerpage.h"
#include "hub.h"
#include "settingspage.h"
#include "tiledialog.h"

#include <QHBoxLayout>
#include <QKeyEvent>

#include <algorithm>

using kit::em;

MainWindow::MainWindow(Hub *hub, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    kit::letShrink(this);
    const QColor strip(0x13, 0x1a, 0x24), ink(0x94, 0xa3, 0xb8), accent = kit::colors().accent, pill(0x1e, 0x3a, 0x52), line(0x1f, 0x29, 0x37);
    Shell *shell = ui->centralwidget;
    shell->nav()->setLooks({strip, ink, accent, pill, strip}, {strip, ink, accent, pill, line});

    auto dashboard = new DashboardPage(hub);
    auto explorer = new ExplorerPage(hub);
    shell->addPage(QStringLiteral("📊"), tr("Dashboard"), dashboard);
    shell->addPage(QStringLiteral("🔎"), tr("Explorer"), explorer);
    shell->addPage(QStringLiteral("🔔"), tr("Alerts"), new AlertsPage(hub));
    shell->addPage(QStringLiteral("⚙️"), tr("Settings"), new SettingsPage(hub));

    auto status = new QFrame;
    status->setObjectName(QStringLiteral("status"));
    status->setStyleSheet(QStringLiteral("#status { background: %1; }").arg(strip.name()));
    auto row = new QHBoxLayout(status);
    row->setContentsMargins(em(), em(0.4), em(), em(0.4));
    row->setSpacing(em(0.5));
    auto dot = new Dot(0.6);
    auto words = new ElideLabel({}, ink);
    row->addWidget(dot);
    row->addWidget(words, 1);
    shell->setHeader(status);
    auto showStatus = [hub, dot, words] {
        dot->setColor(hub->online() ? QColor(0x22, 0xc5, 0x5e) : QColor(0xf5, 0x9e, 0x0b));
        words->setText(hub->status());
    };
    showStatus();
    connect(hub, &Hub::statusChanged, this, showStatus);

    auto edit = [this, hub](int index, const QVariantMap &tile) {
        auto dialog = new TileDialog(hub, index, tile, this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->open();
    };
    connect(dashboard, &DashboardPage::edit, this, edit);
    connect(explorer, &ExplorerPage::makeTile, this, [edit](const QVariantMap &tile) { edit(-1, tile); });

    connect(hub, &Hub::alertsChanged, this, [this, hub] {
        const QVariantList alerts = hub->alerts();
        ui->centralwidget->nav()->setBadge(2, int(std::count_if(alerts.begin(), alerts.end(), [](const QVariant &a) { return a.toMap().value(QStringLiteral("active")).toBool(); })));
    });
    shell->toast()->setFill(QColor(0x7f, 0x1d, 0x1d));
    connect(hub, &Hub::alert, this, [this](const QString &, const QString &message) { ui->centralwidget->toast()->show(QStringLiteral("🔔 ") + message, 5000); });
    connect(shell->toast(), &Toast::clicked, this, [this] { showPage(2); });
    shell->setBackHandler([shell, explorer] { return shell->page() == 1 && explorer->goBack(); });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(int page) { ui->centralwidget->showPage(page); }

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() != Qt::Key_Back || !ui->centralwidget->goBack()) // Android's
        QMainWindow::keyPressEvent(event);
}
