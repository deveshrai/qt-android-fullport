#include "nowplaying.h"
#include "ui_nowplaying.h"

#include "itemviews.h"
#include "kit.h"
#include "music.h"

#include <QPainter>

using kit::em;

NowPlaying::NowPlaying(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::NowPlaying)
    , m_queue(new ItemModel(this))
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->halves->setSpacing(em(3));
    ui->halves->setStretch(0, 1);
    ui->halves->setStretch(1, 1);
    ui->left->setSpacing(em(0.6));
    ui->left->setStretch(0, 1); // the cover takes what the rest leaves
    ui->controls->setSpacing(em(1.1));
    ui->upNextColumn->setContentsMargins(0, 0, 0, 0);
    ui->top->setStretch(1, 1);
    ui->title->setFont(kit::font(1.7, QFont::Bold));
    ui->subtitle->setFont(kit::font(1.05));
    for (QLabel *l : {ui->heading, ui->upNextTitle, ui->sleepNote})
        l->setFont(kit::font(0.8, QFont::DemiBold));
    for (QLabel *l : {ui->position, ui->duration})
        l->setFont(kit::font(0.85));
    for (QLabel *l : {static_cast<QLabel *>(ui->subtitle), ui->heading, ui->upNextTitle, ui->upNextEmpty, ui->sleepNote, ui->position, ui->duration})
        kit::setInk(l, kit::colors().muted);
    ui->play->setSide(4.4);
    ui->previous->setSide(3);
    ui->next->setSide(3);
    ui->volume->setFixedWidth(em(16));
    ui->volumeIcon->setPixmap(QIcon(QStringLiteral(":/icons/volume-2.svg")).pixmap(QSize(em(1.1), em(1.1)), devicePixelRatioF()));
    ui->cover->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->cover->setMinimumHeight(em(8));
    ui->queue->setModel(m_queue);
    ui->queue->setItemDelegate(new TrackDelegate(true, ui->queue));
    ui->queue->setMouseTracking(true);
    ui->queue->setVerticalScrollMode(QListView::ScrollPerPixel);
    kit::fingerScroll(ui->queue);
    connect(ui->close, &RoundButton::clicked, this, &NowPlaying::closed);
}

NowPlaying::~NowPlaying()
{
    delete ui;
}

void NowPlaying::setMusic(Music *music)
{
    m_music = music;
    connect(ui->shuffle, &RoundButton::clicked, music, &Music::toggleShuffle);
    connect(ui->previous, &RoundButton::clicked, music, &Music::previous);
    connect(ui->play, &RoundButton::clicked, music, &Music::togglePlay);
    connect(ui->next, &RoundButton::clicked, music, &Music::next);
    connect(ui->repeat, &RoundButton::clicked, music, &Music::cycleRepeat);
    connect(ui->sleep, &RoundButton::clicked, music, &Music::sleep);
    connect(ui->seek, &SeekBar::moved, music, &Music::seek);
    connect(ui->volume, &SeekBar::moved, music, &Music::setVolume);
    connect(ui->queue, &QListView::clicked, music, [music](const QModelIndex &i) { music->playQueueAt(i.row()); });
    connect(music, &Music::nowChanged, this, &NowPlaying::showNow);
    connect(music, &Music::libraryChanged, this, &NowPlaying::showNow);
    connect(music, &Music::playingChanged, this, &NowPlaying::showNow);
    connect(music, &Music::sleepChanged, this, &NowPlaying::showProgress);
    connect(music, &Music::progressChanged, this, &NowPlaying::showProgress);
    connect(music, &Music::volumeChanged, this, &NowPlaying::showProgress);
    showNow();
}

void NowPlaying::showNow()
{
    const QVariantMap now = m_music->now();
    const bool episode = now.value(QStringLiteral("episode")).toBool();
    auto icon = [](const char *name) { return QIcon(QStringLiteral(":/icons/%1.svg").arg(QLatin1String(name))); };
    const QString tint = now.value(QStringLiteral("tint")).toString();
    m_tint = tint.isEmpty() ? QColor(0x33, 0x33, 0x33) : QColor(tint);
    ui->cover->setItem(now);
    ui->title->setText(now.value(QStringLiteral("title")).toString());
    ui->subtitle->setText(now.value(QStringLiteral("subtitle")).toString());
    ui->play->setIcon(icon(m_music->playing() ? "pause-dark" : "play-dark"));
    ui->previous->setIcon(icon(episode ? "rotate-ccw" : "skip-back"));
    ui->next->setIcon(icon(episode ? "rotate-cw" : "skip-forward"));
    ui->repeat->setIcon(icon(m_music->repeat() == 2 ? "repeat-1" : "repeat"));
    ui->repeat->setOn(m_music->repeat() > 0);
    ui->shuffle->setOn(m_music->shuffle());
    ui->shuffle->setVisible(!episode);
    ui->repeat->setVisible(!episode);
    const QVariantList next = m_music->upNext();
    m_queue->setItems(next);
    ui->upNextEmpty->setVisible(next.isEmpty());
    showProgress();
    update();
}

void NowPlaying::showProgress()
{
    const double duration = m_music->duration();
    ui->seek->setValue(duration > 0 ? m_music->position() / duration : 0);
    ui->position->setText(m_music->clock(m_music->position()));
    ui->duration->setText(m_music->clock(duration));
    ui->volume->setValue(m_music->volume());
    ui->sleepNote->setText(m_music->sleepNote());
    ui->sleep->setOn(!m_music->sleepNote().isEmpty());
}

void NowPlaying::setCompact(bool compact)
{
    ui->upNext->setVisible(!compact); // it would squeeze the cover
    const int side = em(compact ? 0.4 : 1.6);
    ui->halves->setContentsMargins(side, em(0.4), side, compact ? 0 : em());
    ui->controls->setSpacing(em(compact ? 0.7 : 1.1));
}

void NowPlaying::paintEvent(QPaintEvent *)
{
    QLinearGradient gradient(0, 0, 0, height());
    gradient.setColorAt(0, m_tint.darker(160));
    gradient.setColorAt(0.75, kit::colors().window);
    QPainter(this).fillRect(rect(), gradient);
}
