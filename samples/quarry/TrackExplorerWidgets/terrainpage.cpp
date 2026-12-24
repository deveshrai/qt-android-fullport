#include "terrainpage.h"
#include "ui_terrainpage.h"

#include "kit.h"
#include "library.h"
#include "terrain.h"

#include <QTimer>

using kit::em;

TerrainPage::TerrainPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TerrainPage)
    , m_terrain(new Terrain(this))
    , m_fly(new QTimer(this))
{
    ui->setupUi(this);
    ui->column->setContentsMargins(0, 0, 0, 0);
    ui->column->setSpacing(0);
    ui->column->setStretch(0, 1);
    ui->bar->setContentsMargins(em(), em(0.5), em(), em(0.5));
    ui->bar->setSpacing(em(0.7));
    ui->exaggeration->setMinimumHeight(em(1.8));
    kit::setInk(ui->ground, kit::colors().muted);
    ui->skyColumn->setContentsMargins(0, 0, 0, 0);
    ui->sky->setStyleSheet(QStringLiteral("QFrame#sky { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #0b1220, stop:1 #1e293b); }"));
    ui->view->lookFrom(-35, 35);
    connect(m_terrain, &Terrain::changed, this, [this] {
        ui->view->setScene(m_terrain->scene());
        ui->ground->setText(m_terrain->fromTiles() ? tr("Ground: elevation tiles") : tr("Ground: from the track"));
    });
    m_fly->setInterval(16);
    connect(m_fly, &QTimer::timeout, this, [this] { ui->view->turnBy(-0.4, 0); });
    connect(ui->fly, &QPushButton::clicked, this, [this] { setFlying(!m_fly->isActive()); });
    connect(ui->view, &SceneWidget::touched, this, [this] { setFlying(false); });
    connect(ui->exaggeration, &QSlider::valueChanged, this, [this](int v) {
        m_terrain->setExaggeration(v / 10.0);
        ui->heights->setText(tr("Heights ×%1").arg(v / 10.0, 0, 'f', 1));
    });
}

TerrainPage::~TerrainPage()
{
    delete ui;
}

void TerrainPage::setLibrary(Library *library)
{
    m_library = library;
    connect(library, &Library::currentChanged, this, [this] {
        if (isVisible())
            load();
    });
}

void TerrainPage::setMarker(int point) { m_terrain->setMarker(point); }

void TerrainPage::setFlying(bool flying)
{
    if (flying)
        m_fly->start();
    else
        m_fly->stop();
    ui->fly->setText(flying ? tr("Stop") : tr("Fly around"));
}

void TerrainPage::load() { m_terrain->setTrack(m_library->terrain()); }

void TerrainPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    load();
}
