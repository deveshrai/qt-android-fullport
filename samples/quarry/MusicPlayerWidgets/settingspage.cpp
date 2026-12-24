#include "settingspage.h"
#include "ui_settingspage.h"

#include "kit.h"
#include "music.h"

#include <QFileDialog>

using kit::em;

SettingsPage::SettingsPage(QWidget *parent)
    : QScrollArea(parent)
    , ui(new Ui::SettingsPage)
{
    ui->setupUi(this);
    ui->title->setFont(kit::font(1.9, QFont::Bold));
    for (QLabel *l : {ui->musicTitle, ui->podcastTitle, ui->aboutTitle})
        l->setFont(kit::font(1.1, QFont::DemiBold));
    for (QLabel *l : {ui->libraryNote, ui->downloadsNote, ui->about})
        kit::setInk(l, kit::colors().muted);
    ui->folder->setElideMode(Qt::ElideLeft);
    ui->column->setSpacing(em());
    for (Card *card : {ui->musicCard, ui->podcastCard, ui->aboutCard}) {
        card->setMaximumWidth(em(40));
        card->layout()->setContentsMargins(em(), em(), em(), em());
        card->layout()->setSpacing(em(0.6));
        card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    }
    auto flow = new FlowLayout(em(0.5), em(0.5)); // on the next line when there's no more room
    for (QPushButton *b : {ui->choose, ui->rescan, ui->samples})
        flow->addWidget(b);
    ui->musicButtons->setLayout(flow);
    kit::fingerScroll(this);
}

SettingsPage::~SettingsPage()
{
    delete ui;
}

void SettingsPage::setMusic(Music *music)
{
    m_music = music;
    connect(ui->choose, &QPushButton::clicked, this, [this] {
        m_music->chooseMusic(QFileDialog::getExistingDirectoryUrl(window(), tr("Where's your music?")));
    });
    connect(ui->rescan, &QPushButton::clicked, music, &Music::rescan);
    connect(ui->samples, &QPushButton::clicked, music, &Music::useSamples);
    connect(ui->deleteDownloads, &QPushButton::clicked, music, &Music::deleteDownloads);
    connect(music, &Music::libraryChanged, this, &SettingsPage::refresh);
    connect(music, &Music::showsChanged, this, &SettingsPage::refresh);
    refresh();
}

void SettingsPage::refresh()
{
    ui->folder->setText(m_music->musicDir());
    ui->libraryNote->setText(m_music->libraryNote());
    ui->downloadsNote->setText(m_music->downloadsNote());
    ui->deleteDownloads->setText(m_music->deleteArmed() ? tr("Press again to delete them") : tr("Delete downloads"));
}

void SettingsPage::setCompact(bool compact)
{
    ui->column->setContentsMargins(em(compact ? 1 : 2), em(), em(compact ? 1 : 2), em());
}
