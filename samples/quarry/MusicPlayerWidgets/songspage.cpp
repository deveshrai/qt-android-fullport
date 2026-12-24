#include "songspage.h"
#include "ui_songspage.h"

#include "covers.h"
#include "itemviews.h"
#include "kit.h"
#include "music.h"

using kit::em;

SongsPage::SongsPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SongsPage)
    , m_songs(new ItemModel(this))
{
    ui->setupUi(this);
    ui->title->setFont(kit::font(1.9, QFont::Bold));
    kit::setInk(ui->empty, kit::colors().muted);
    ui->empty->setAlignment(Qt::AlignCenter);
    ui->empty->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    ui->column->setSpacing(em(0.6));
    ui->list->setModel(m_songs);
    ui->list->setItemDelegate(new TrackDelegate(true, ui->list));
    ui->list->setUniformItemSizes(true);
    ui->list->setMouseTracking(true);
    ui->list->setVerticalScrollMode(QListView::ScrollPerPixel);
    kit::fingerScroll(ui->list);
    connect(Covers::instance(), &Covers::ready, ui->list->viewport(), qOverload<>(&QWidget::update));
}

SongsPage::~SongsPage()
{
    delete ui;
}

void SongsPage::setMusic(Music *music)
{
    m_music = music;
    connect(ui->search, &QLineEdit::textChanged, music, &Music::setSearch);
    connect(ui->list, &QListView::clicked, music, [music](const QModelIndex &i) { music->playSong(i.row()); });
    connect(music, &Music::libraryChanged, this, &SongsPage::refresh);
    connect(music, &Music::nowChanged, this, &SongsPage::refresh);
    refresh();
}

void SongsPage::refresh()
{
    const QVariantList songs = m_music->songs();
    m_songs->setItems(songs);
    ui->list->setVisible(!songs.isEmpty());
    ui->empty->setVisible(songs.isEmpty());
    ui->empty->setText(m_music->search().isEmpty() ? tr("No songs yet.") : tr("No song matches “%1”.").arg(m_music->search()));
}

void SongsPage::setCompact(bool compact)
{
    ui->column->setContentsMargins(em(compact ? 1 : 2), em(), em(compact ? 1 : 2), 0);
}
