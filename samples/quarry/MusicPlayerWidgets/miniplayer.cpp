#include "miniplayer.h"
#include "ui_miniplayer.h"

#include "kit.h"
#include "music.h"

#include <QMouseEvent>
#include <QPainter>

using kit::em;

MiniPlayer::MiniPlayer(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MiniPlayer)
{
    ui->setupUi(this);
    ui->row->setContentsMargins(em(), em(0.4), em(), em(0.4));
    ui->row->setSpacing(em(0.6));
    for (QLayout *l : {static_cast<QLayout *>(ui->whatRow), static_cast<QLayout *>(ui->timeRow), static_cast<QLayout *>(ui->volumeRow)})
        l->setContentsMargins(0, 0, 0, 0);
    ui->whatRow->setSpacing(em(0.8));
    ui->names->setSpacing(0);
    ui->title->setFont(kit::font(1, QFont::DemiBold));
    ui->subtitle->setFont(kit::font(0.85));
    for (QLabel *l : {static_cast<QLabel *>(ui->subtitle), ui->position, ui->duration})
        kit::setInk(l, kit::colors().muted);
    for (QLabel *l : {ui->position, ui->duration})
        l->setFont(kit::font(0.8));
    ui->volumeIcon->setPixmap(QIcon(QStringLiteral(":/icons/volume-2.svg")).pixmap(QSize(em(1.1), em(1.1)), devicePixelRatioF()));
    ui->timeBar->setFixedWidth(em(16));
    ui->volumeBar->setFixedWidth(em(8.5));
    ui->names->insertStretch(0);
    ui->names->addStretch();
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

MiniPlayer::~MiniPlayer()
{
    delete ui;
}

void MiniPlayer::setMusic(Music *music)
{
    m_music = music;
    connect(ui->shuffle, &RoundButton::clicked, music, &Music::toggleShuffle);
    connect(ui->previous, &RoundButton::clicked, music, &Music::previous);
    connect(ui->play, &RoundButton::clicked, music, &Music::togglePlay);
    connect(ui->next, &RoundButton::clicked, music, &Music::next);
    connect(ui->repeat, &RoundButton::clicked, music, &Music::cycleRepeat);
    connect(ui->seek, &SeekBar::moved, music, &Music::seek);
    connect(ui->volume, &SeekBar::moved, music, &Music::setVolume);
    connect(ui->open, &RoundButton::clicked, this, &MiniPlayer::opened);
    connect(music, &Music::nowChanged, this, &MiniPlayer::showNow);
    connect(music, &Music::libraryChanged, this, &MiniPlayer::showNow); // its tags may have been read just now
    connect(music, &Music::playingChanged, this, &MiniPlayer::showNow);
    connect(music, &Music::progressChanged, this, &MiniPlayer::showProgress);
    connect(music, &Music::volumeChanged, this, &MiniPlayer::showProgress);
    showNow();
}

void MiniPlayer::showNow()
{
    const QVariantMap now = m_music->now();
    const QString title = now.value(QStringLiteral("title")).toString();
    const bool episode = now.value(QStringLiteral("episode")).toBool();
    auto icon = [](const char *name) { return QIcon(QStringLiteral(":/icons/%1.svg").arg(QLatin1String(name))); };
    ui->cover->setItem(now);
    ui->title->setText(title.isEmpty() ? tr("Nothing playing") : title);
    ui->subtitle->setText(title.isEmpty() ? tr("Choose an album, a song or an episode") : now.value(QStringLiteral("subtitle")).toString());
    ui->play->setIcon(icon(m_music->playing() ? "pause-dark" : "play-dark"));
    ui->previous->setIcon(icon(episode ? "rotate-ccw" : "skip-back"));
    ui->next->setIcon(icon(episode ? "rotate-cw" : "skip-forward"));
    ui->repeat->setIcon(icon(m_music->repeat() == 2 ? "repeat-1" : "repeat"));
    ui->repeat->setOn(m_music->repeat() > 0);
    ui->shuffle->setOn(m_music->shuffle());
    ui->shuffle->setEnabled(!episode);
    ui->repeat->setEnabled(!episode);
    showProgress();
}

void MiniPlayer::showProgress()
{
    const double duration = m_music->duration();
    m_through = duration > 0 ? m_music->position() / duration : 0;
    ui->seek->setValue(m_through);
    ui->position->setText(m_music->clock(m_music->position()));
    ui->duration->setText(m_music->clock(duration));
    ui->volume->setValue(m_music->volume());
    update();
}

void MiniPlayer::setCompact(bool compact)
{
    m_compact = compact;
    setFixedHeight(em(compact ? 4 : 5.4));
    ui->cover->setFixedSize(em(compact ? 2.8 : 3.6), em(compact ? 2.8 : 3.6));
    ui->play->setSide(compact ? 2.6 : 3);
    placeBars();
}

// The bars and the other buttons, as far as there's room for them.
void MiniPlayer::placeBars()
{
    const bool roomy = !m_compact && width() >= em(58);
    for (QWidget *w : {static_cast<QWidget *>(ui->timeBar), static_cast<QWidget *>(ui->volumeBar), static_cast<QWidget *>(ui->open)})
        w->setVisible(roomy);
    for (RoundButton *b : {ui->shuffle, ui->previous, ui->repeat})
        b->setVisible(!m_compact);
    ui->what->setMaximumWidth(m_compact ? QWIDGETSIZE_MAX : em(16));
    ui->what->setMinimumWidth(m_compact ? 0 : em(roomy ? 16 : 11));
    ui->what->setSizePolicy(m_compact ? QSizePolicy::Expanding : QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void MiniPlayer::resizeEvent(QResizeEvent *event)
{
    placeBars();
    QWidget::resizeEvent(event);
}

void MiniPlayer::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), kit::colors().alternate);
    p.fillRect(0, 0, width(), 1, kit::colors().line);
    if (ui->timeBar->isHidden()) // the progress as a line
        p.fillRect(QRectF(0, 1, width() * m_through, em() * 0.15), kit::colors().accent);
}

void MiniPlayer::mouseReleaseEvent(QMouseEvent *event)
{
    if (ui->what->geometry().contains(event->position().toPoint()) && !m_music->now().isEmpty())
        emit opened();
}
