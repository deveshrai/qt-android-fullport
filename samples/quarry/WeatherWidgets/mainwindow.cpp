#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "airportspage.h"
#include "alertspage.h"
#include "historypage.h"
#include "kit.h"
#include "overviewpage.h"
#include "placespane.h"
#include "radarpage.h"
#include "service.h"
#include "settingspage.h"

#include <QKeyEvent>

using kit::em;

static const char *const kNames[] = {"places", "overview", "alerts", "radar", "airports", "history", "settings"};

MainWindow::MainWindow(Service *service, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_service(service)
    , m_places(new PlacesPane(service))
{
    ui->setupUi(this);
    ui->row->setContentsMargins(0, 0, 0, 0);
    ui->row->setSpacing(0);
    ui->row->setStretch(1, 1);
    ui->main->setSpacing(0);
    ui->sidebar->setFixedWidth(em(17));
    ui->sidebarColumn->setContentsMargins(em(0.8), em(0.8), em(0.8), em(0.8));
    ui->sidebarColumn->addWidget(m_places, 1);
    ui->title->setFont(kit::font(1.6, QFont::Bold));
    ui->error->setContentsMargins(em(0.5), em(0.3), em(0.5), em(0.3));
    ui->placesColumn->setContentsMargins(em(), em(), em(), em());
    kit::letShrink(this);

    // Places comes first; a wide window has them at the side instead.
    for (const QString &name : {tr("Places"), tr("Overview"), tr("Alerts"), tr("Radar"), tr("Airports"), tr("History"), tr("Settings")})
        ui->tabs->addTab(name);
    ui->tabs->setTabVisible(0, false);
    ui->tabs->setCurrentIndex(1);
    ui->main->removeWidget(ui->tabs);
    QScrollArea *strip = kit::strip(ui->tabs);
    strip->setObjectName(QStringLiteral("strip"));
    ui->main->insertWidget(0, strip);
    ui->pages->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    for (QWidget *page : {static_cast<QWidget *>(new OverviewPage(service)), static_cast<QWidget *>(new AlertsPage(service)), static_cast<QWidget *>(new RadarPage(service)),
                          static_cast<QWidget *>(new AirportsPage(service)), static_cast<QWidget *>(new HistoryPage(service)), static_cast<QWidget *>(new SettingsPage(service))})
        ui->pages->addWidget(page);
    ui->pages->setCurrentIndex(1);

    connect(ui->tabs, &QTabBar::currentChanged, ui->pages, &QStackedWidget::setCurrentIndex);
    connect(m_places, &PlacesPane::picked, this, [this] {
        if (ui->tabs->currentIndex() == 0)
            ui->tabs->setCurrentIndex(1);
    });
    connect(service, &Service::changed, this, &MainWindow::showError);
    showError();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(const QString &name)
{
    for (int i = 1; i < ui->tabs->count(); ++i)
        if (name.compare(QLatin1String(kNames[i]), Qt::CaseInsensitive) == 0)
            ui->tabs->setCurrentIndex(i);
}

void MainWindow::showError()
{
    QString text = m_service->error();
    ui->error->setVisible(!text.isEmpty());
    if (const qint64 fetched = m_service->entry().fetched; fetched && !text.isEmpty())
        text += QStringLiteral(" · ") + tr("showing the forecast from %1").arg(Service::age(fetched));
    ui->error->setText(text);
}

void MainWindow::setWide(bool wide)
{
    m_wide = wide;
    ui->sidebar->setVisible(wide);
    if (wide && ui->tabs->currentIndex() == 0)
        ui->tabs->setCurrentIndex(1);
    ui->tabs->setTabVisible(0, !wide);
    if (wide)
        ui->sidebarColumn->addWidget(m_places, 1);
    else
        ui->placesColumn->addWidget(m_places);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    if (const bool wide = width() >= em(44); wide != m_wide)
        setWide(wide);
    QMainWindow::resizeEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Back && ui->tabs->currentIndex() != 1) // Android's Back
        ui->tabs->setCurrentIndex(1);
    else
        QMainWindow::keyPressEvent(event);
}
