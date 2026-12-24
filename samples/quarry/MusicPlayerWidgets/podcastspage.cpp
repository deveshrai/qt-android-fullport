#include "podcastspage.h"
#include "ui_podcastspage.h"

#include "kit.h"
#include "music.h"

using kit::em;

PodcastsPage::PodcastsPage(QWidget *parent)
    : QStackedWidget(parent)
    , ui(new Ui::PodcastsPage)
    , m_shows(new ItemModel(this))
    , m_episodes(new ItemModel(this))
{
    ui->setupUi(this);
    ui->title->setFont(kit::font(1.9, QFont::Bold));
    ui->showKind->setFont(kit::font(0.75, QFont::DemiBold));
    ui->showBy->setFont(kit::font(1.1, QFont::DemiBold));
    for (QLabel *l : {ui->note, ui->showKind, ui->description})
        kit::setInk(l, kit::colors().muted);
    ui->showNames->setSpacing(em(0.3));
    ui->showNames->setStretch(0, 1);
    for (QLayout *l : {static_cast<QLayout *>(ui->showGrid), static_cast<QLayout *>(ui->showNames)})
        l->setContentsMargins(0, 0, 0, 0);
    ui->showGrid->setSpacing(em(1.4));
    ui->showColumn->setSpacing(em());
    ui->allColumn->setSpacing(em());
    ui->tiles->setModel(m_shows);
    ui->tiles->setItemDelegate(new TileDelegate("meta", ui->tiles));
    auto episodes = new EpisodeDelegate(ui->episodes);
    ui->episodes->setModel(m_episodes);
    ui->episodes->setItemDelegate(episodes);
    kit::fingerScroll(ui->tiles);
    kit::fingerScroll(ui->show);
    connect(episodes, &EpisodeDelegate::play, this, [this](int i) { m_music->playEpisode(i); });
    connect(episodes, &EpisodeDelegate::download, this, [this](int i) { m_music->downloadEpisode(i); });
    connect(episodes, &EpisodeDelegate::mark, this, [this](int i) { m_music->markEpisode(i); });
    connect(ui->follow, &QPushButton::clicked, this, &PodcastsPage::follow);
    connect(ui->feed, &QLineEdit::returnPressed, this, &PodcastsPage::follow);
}

PodcastsPage::~PodcastsPage()
{
    delete ui;
}

void PodcastsPage::setMusic(Music *music)
{
    m_music = music;
    connect(ui->tiles, &QListView::clicked, music, [music](const QModelIndex &i) { music->setOpenShow(i.row()); });
    connect(ui->back, &QPushButton::clicked, music, [music] { music->setOpenShow(-1); });
    connect(ui->refresh, &QPushButton::clicked, music, &Music::refreshFeeds);
    connect(ui->unfollow, &QPushButton::clicked, music, &Music::unsubscribe);
    connect(music, &Music::showsChanged, this, &PodcastsPage::refresh);
    connect(music, &Music::nowChanged, this, &PodcastsPage::refresh);
    refresh();
}

void PodcastsPage::follow()
{
    if (ui->feed->text().trimmed().isEmpty())
        return;
    m_music->addFeed(ui->feed->text());
    ui->feed->clear();
}

void PodcastsPage::refresh()
{
    const QVariantList shows = m_music->shows();
    m_shows->setItems(shows);
    ui->note->setVisible(m_music->fetching() || shows.isEmpty());
    ui->note->setText(m_music->fetching() ? tr("Reading the feed…") : tr("Follow a show by its feed address: most podcast sites give it under RSS."));
    const bool open = m_music->openShow() >= 0;
    if (open) {
        const QVariantMap show = m_music->show();
        ui->cover->setItem(show);
        ui->showTitle->setText(show.value(QStringLiteral("title")).toString());
        ui->showBy->setText(show.value(QStringLiteral("author")).toString());
        QString description = show.value(QStringLiteral("description")).toString();
        if (description.size() > 400)
            description = description.left(400).trimmed() + QStringLiteral("…");
        ui->description->setText(description);
        m_episodes->setItems(show.value(QStringLiteral("episodes")).toList());
    }
    setCurrentWidget(open ? static_cast<QWidget *>(ui->show) : ui->all);
}

void PodcastsPage::setCompact(bool compact)
{
    const int side = compact ? em() : em(2);
    ui->allColumn->setContentsMargins(side, em(), side, 0);
    ui->showColumn->setContentsMargins(side, em(), side, em());
    ui->refresh->setText(compact ? QString() : tr("Refresh"));
    ui->tiles->setTileWidth(em(compact ? 9.5 : 11));
    ui->cover->setFixedSize(em(compact ? 13 : 12), em(compact ? 13 : 12));
    ui->showTitle->setFont(kit::font(compact ? 1.9 : 2.6, QFont::Bold));
    ui->showGrid->addWidget(ui->cover, 0, 0, compact ? Qt::AlignHCenter : Qt::AlignTop);
    ui->showGrid->addWidget(ui->showInfo, compact ? 1 : 0, compact ? 0 : 1);
    ui->showGrid->setColumnStretch(0, compact ? 1 : 0);
    ui->showGrid->setColumnStretch(1, compact ? 0 : 1);
    ui->showGrid->setHorizontalSpacing(compact ? 0 : em(1.8));
}
