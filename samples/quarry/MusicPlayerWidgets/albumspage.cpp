#include "albumspage.h"
#include "ui_albumspage.h"

#include "kit.h"
#include "music.h"

using kit::em;

AlbumsPage::AlbumsPage(QWidget *parent)
    : QStackedWidget(parent)
    , ui(new Ui::AlbumsPage)
    , m_albums(new ItemModel(this))
    , m_tracks(new ItemModel(this))
{
    ui->setupUi(this);
    ui->title->setFont(kit::font(1.9, QFont::Bold));
    ui->note->setFont(kit::font(0.85));
    ui->albumKind->setFont(kit::font(0.75, QFont::DemiBold));
    ui->albumBy->setFont(kit::font(1.15, QFont::DemiBold));
    for (QLabel *l : {ui->note, ui->empty, ui->albumKind, ui->albumMeta})
        kit::setInk(l, kit::colors().muted);
    ui->empty->setAlignment(Qt::AlignCenter);
    ui->empty->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    ui->albumNames->setSpacing(em(0.3));
    ui->albumNames->setStretch(0, 1);
    for (QLayout *l : {static_cast<QLayout *>(ui->albumGrid), static_cast<QLayout *>(ui->albumNames)})
        l->setContentsMargins(0, 0, 0, 0);
    ui->albumGrid->setSpacing(em(1.4));
    ui->albumColumn->setSpacing(em());
    ui->tiles->setModel(m_albums);
    ui->tiles->setItemDelegate(new TileDelegate("artist", ui->tiles));
    ui->tracks->setModel(m_tracks);
    ui->tracks->setItemDelegate(new TrackDelegate(false, ui->tracks));
    kit::fingerScroll(ui->tiles);
    kit::fingerScroll(ui->album);
}

AlbumsPage::~AlbumsPage()
{
    delete ui;
}

void AlbumsPage::setMusic(Music *music)
{
    m_music = music;
    connect(ui->tiles, &QListView::clicked, music, [music](const QModelIndex &i) { music->setOpenAlbum(i.row()); });
    connect(ui->back, &QPushButton::clicked, music, [music] { music->setOpenAlbum(-1); });
    connect(ui->play, &QPushButton::clicked, music, [music] { music->playAlbum(false); });
    connect(ui->shuffle, &QPushButton::clicked, music, [music] { music->playAlbum(true); });
    connect(ui->tracks, &QListView::clicked, music, [music](const QModelIndex &i) { music->playAlbumTrack(i.row()); });
    connect(music, &Music::libraryChanged, this, &AlbumsPage::refresh);
    connect(music, &Music::nowChanged, this, &AlbumsPage::refresh); // the playing one is marked
    refresh();
}

void AlbumsPage::refresh()
{
    const QVariantList albums = m_music->albums();
    m_albums->setItems(albums);
    ui->tiles->setVisible(!albums.isEmpty());
    ui->empty->setVisible(albums.isEmpty() && !m_music->scanning());
    ui->note->setText(m_music->scanning() ? m_music->libraryNote() : QString());
    const bool open = m_music->openAlbum() >= 0;
    if (open) {
        const QVariantMap album = m_music->album();
        ui->cover->setItem(album);
        ui->albumTitle->setText(album.value(QStringLiteral("title")).toString());
        ui->albumBy->setText(album.value(QStringLiteral("artist")).toString());
        ui->albumMeta->setText(album.value(QStringLiteral("meta")).toString());
        m_tracks->setItems(album.value(QStringLiteral("tracks")).toList());
    }
    setCurrentWidget(open ? static_cast<QWidget *>(ui->album) : ui->all);
}

void AlbumsPage::setCompact(bool compact)
{
    const int side = compact ? em() : em(2);
    ui->allColumn->setContentsMargins(side - em(0.4), em(), side - em(0.4), 0);
    ui->head->setContentsMargins(em(0.4), 0, em(0.4), 0);
    ui->albumColumn->setContentsMargins(side, em(), side, em());
    ui->tiles->setTileWidth(em(compact ? 9.5 : 11));
    ui->cover->setFixedSize(em(compact ? 16 : 15), em(compact ? 16 : 15));
    ui->albumTitle->setFont(kit::font(compact ? 1.9 : 2.6, QFont::Bold));
    // The cover beside the title, or over it.
    ui->albumGrid->addWidget(ui->cover, 0, 0, compact ? Qt::AlignHCenter : Qt::AlignTop);
    ui->albumGrid->addWidget(ui->albumInfo, compact ? 1 : 0, compact ? 0 : 1);
    ui->albumGrid->setColumnStretch(0, compact ? 1 : 0);
    ui->albumGrid->setColumnStretch(1, compact ? 0 : 1);
    ui->albumGrid->setHorizontalSpacing(compact ? 0 : em(1.8));
}
