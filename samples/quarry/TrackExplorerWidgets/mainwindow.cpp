#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "kit.h"
#include "library.h"

#include <QKeyEvent>
#include <QTabBar>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_library(new Library(this))
{
    ui->setupUi(this);
    kit::letShrink(this);
    for (QLayout *l : {static_cast<QLayout *>(ui->column), static_cast<QLayout *>(ui->row), static_cast<QLayout *>(ui->main), static_cast<QLayout *>(ui->sidebarColumn),
                       static_cast<QLayout *>(ui->listColumn)}) {
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(0);
    }
    ui->column->setStretch(0, 1);
    ui->row->setStretch(1, 1);
    ui->main->setStretch(1, 1);
    ui->sidebar->setFixedWidth(em(19));

    ui->tabs->addTab(tr("Map"));
    ui->tabs->addTab(tr("3D"));
    kit::underline(ui->tabs);
    connect(ui->tabs, &QTabBar::tabBarClicked, this, [this](int i) { showPage(i == 1 ? Terrain : Map); });
    ui->nav->setRail(false);
    ui->nav->addPage(QStringLiteral("📋"), tr("Activities"));
    ui->nav->addPage(QStringLiteral("🗺️"), tr("Map"));
    ui->nav->addPage(QStringLiteral("⛰️"), tr("3D"));
    ui->nav->addPage(QStringLiteral("⚙️"), tr("Settings"));
    connect(ui->nav, &NavPane::picked, this, [this](int page) { showPage(Page(page)); });

    ui->list->setLibrary(m_library);
    ui->mapPage->setLibrary(m_library);
    ui->terrainPage->setLibrary(m_library);
    ui->settingsPage->setLibrary(m_library);
    connect(ui->list, &ActivityList::opened, this, [this] {
        if (ui->pages->currentIndex() == Activities || ui->pages->currentIndex() == Settings)
            showPage(Map);
    });
    connect(ui->list, &ActivityList::showSettings, this, [this] { showPage(Settings); });
    connect(ui->mapPage, &MapPage::markerMoved, this, &MainWindow::setMarker);
    connect(m_library, &Library::currentChanged, this, [this] {
        setMarker(-1);
        const QString name = m_library->summary().value(QStringLiteral("name")).toString();
        setWindowTitle(name.isEmpty() ? tr("Track Explorer") : tr("%1 · Track Explorer").arg(name));
    });
    showPage(Map);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::openActivity(int index)
{
    if (index >= 0 && index < m_library->activities().size())
        m_library->open(index);
}

void MainWindow::setMarker(int point)
{
    ui->mapPage->setMarker(point);
    ui->terrainPage->setMarker(point);
}

void MainWindow::showPage(Page page)
{
    ui->pages->setCurrentIndex(m_wide && page == Activities ? Map : page);
    ui->nav->setCurrent(page);
    ui->tabs->setCurrentIndex(page == Terrain ? 1 : 0);
    ui->tabs->setVisible(m_wide && page != Settings);
}

void MainWindow::arrange()
{
    ui->sidebar->setVisible(m_wide);
    ui->nav->setVisible(!m_wide);
    ui->list->setSettingsShown(m_wide);
    // One list: in the sidebar, or on its own page.
    (m_wide ? ui->sidebarColumn : ui->listColumn)->addWidget(ui->list);
    showPage(Page(ui->pages->currentIndex()));
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    if (const bool wide = width() >= em(44); wide != m_wide) {
        m_wide = wide;
        arrange();
    } else if (ui->nav->isVisible() == m_wide) {
        arrange();
    }
    QMainWindow::resizeEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Back && !m_wide && ui->pages->currentIndex() != Activities) // Android's
        showPage(Activities);
    else
        QMainWindow::keyPressEvent(event);
}
