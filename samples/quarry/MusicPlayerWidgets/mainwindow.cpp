#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "kit.h"

#include <QKeyEvent>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_music(new Music(this))
    , m_toast(new Toast(this, kit::colors().button))
{
    ui->setupUi(this);
    ui->grid->setContentsMargins(0, 0, 0, 0);
    ui->grid->setSpacing(0);
    ui->grid->setColumnStretch(1, 1);
    ui->grid->setRowStretch(0, 1);
    ui->sidebar->setFixedWidth(em(14));
    ui->sidebarColumn->setContentsMargins(em(), em(), em(), em());
    ui->sidebarColumn->setSpacing(em(0.3));
    ui->brandRow->setContentsMargins(0, 0, 0, em(0.8));
    ui->brandNames->setSpacing(0);
    ui->logo->setFixedSize(em(2.4), em(2.4));
    ui->logo->setAlignment(Qt::AlignCenter);
    ui->logo->setFont(kit::font(1.4, QFont::Bold));
    ui->brand->setFont(kit::font(1.15, QFont::DemiBold));
    ui->brandNote->setFont(kit::font(0.8));
    kit::setInk(ui->brandNote, kit::colors().muted);
    kit::letShrink(this);

    const QList<QPushButton *> pages{ui->navAlbums, ui->navSongs, ui->navPodcasts, ui->navSettings};
    for (int i = 0; i < pages.size(); ++i) {
        pages.at(i)->setIconSize({em(1.2), em(1.2)});
        connect(pages.at(i), &QPushButton::clicked, this, [this, i] { showPage(i); });
    }
    ui->nav->addPage(QStringLiteral("💿"), tr("Albums"));
    ui->nav->addPage(QStringLiteral("🎵"), tr("Songs"));
    ui->nav->addPage(QStringLiteral("🎙"), tr("Podcasts"));
    ui->nav->addPage(QStringLiteral("⚙️"), tr("Settings"));
    ui->nav->setRail(false);
    connect(ui->nav, &NavPane::picked, this, &MainWindow::showPage);
    connect(ui->mini, &MiniPlayer::opened, this, [this] { showNow(true); });
    connect(ui->now, &NowPlaying::closed, this, [this] { showNow(false); });
    connect(m_music, &Music::toastChanged, this, [this] {
        if (!m_music->toast().isEmpty())
            m_toast->show(m_music->toast());
    });

    ui->albums->setMusic(m_music);
    ui->songs->setMusic(m_music);
    ui->podcasts->setMusic(m_music);
    ui->settings->setMusic(m_music);
    ui->mini->setMusic(m_music);
    ui->now->setMusic(m_music);
    ui->navAlbums->setChecked(true);
    arrange();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(int page)
{
    if (page == ui->pages->currentIndex()) {
        if (page == Albums)
            m_music->setOpenAlbum(-1);
        else if (page == Podcasts)
            m_music->setOpenShow(-1);
    }
    ui->pages->setCurrentIndex(page);
    ui->nav->setCurrent(page);
    const QList<QPushButton *> pages{ui->navAlbums, ui->navSongs, ui->navPodcasts, ui->navSettings};
    pages.at(page)->setChecked(true);
}

void MainWindow::showNow(bool open) { ui->centralwidget->setCurrentWidget(open ? static_cast<QWidget *>(ui->now) : ui->player); }

// Android's Back: out of Now Playing, an album or a show, then to the first page.
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Back) {
        const int page = ui->pages->currentIndex();
        if (ui->centralwidget->currentWidget() == ui->now)
            showNow(false);
        else if (page == Albums && m_music->openAlbum() >= 0)
            m_music->setOpenAlbum(-1);
        else if (page == Podcasts && m_music->openShow() >= 0)
            m_music->setOpenShow(-1);
        else if (page != Albums)
            showPage(Albums);
        else
            QMainWindow::keyPressEvent(event); // and Android puts the app away
        return;
    }
    if (event->key() == Qt::Key_Space)
        m_music->togglePlay();
    else
        QMainWindow::keyPressEvent(event);
}

void MainWindow::arrange()
{
    ui->sidebar->setVisible(m_wide);
    ui->nav->setVisible(!m_wide);
    ui->albums->setCompact(!m_wide);
    ui->songs->setCompact(!m_wide);
    ui->podcasts->setCompact(!m_wide);
    ui->settings->setCompact(!m_wide);
    ui->mini->setCompact(!m_wide);
    ui->now->setCompact(!m_wide);
    m_toast->setBottom(em(m_wide ? 5.4 : 8));
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    if (const bool wide = width() >= em(44); wide != m_wide) {
        m_wide = wide;
        arrange();
    }
    QMainWindow::resizeEvent(event);
}
