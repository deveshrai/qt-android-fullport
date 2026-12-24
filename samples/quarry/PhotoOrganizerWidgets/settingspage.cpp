#include "settingspage.h"
#include "ui_settingspage.h"

#include "kit.h"
#include "library.h"
#include "thumbs.h"

#include <QFileDialog>

using kit::em;

SettingsPage::SettingsPage(QWidget *parent)
    : QScrollArea(parent)
    , ui(new Ui::SettingsPage)
{
    ui->setupUi(this);
    ui->titles->setSpacing(0);
    ui->column->setSpacing(em());
    for (QLabel *l : {static_cast<QLabel *>(ui->note), ui->foldersNote, ui->thumbsNote}) {
        l->setFont(kit::font(0.8));
        kit::setInk(l, kit::colors().muted);
    }
    for (QLabel *l : {ui->foldersTitle, ui->thumbsTitle})
        l->setFont(kit::font(1, QFont::Bold));
    for (Card *card : {ui->foldersCard, ui->thumbsCard}) {
        card->setMaximumWidth(em(40));
        card->layout()->setContentsMargins(em(), em(), em(), em());
        card->layout()->setSpacing(em(0.6));
        card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    }
    auto row = [](QWidget *box, std::initializer_list<QPushButton *> buttons) { // on the next line when there's no more room
        auto flow = new FlowLayout(em(0.5), em(0.5));
        for (QPushButton *b : buttons)
            flow->addWidget(b);
        box->setLayout(flow);
    };
    row(ui->folderButtons, {ui->addFolder, ui->rescan, ui->import_});
    row(ui->thumbsButtons, {ui->clearThumbs, ui->samples});
    auto folders = new QVBoxLayout(ui->folders);
    folders->setContentsMargins(0, 0, 0, 0);
    folders->setSpacing(em(0.3));
    kit::fingerScroll(this);
}

SettingsPage::~SettingsPage()
{
    delete ui;
}

void SettingsPage::setLibrary(Library *library)
{
    m_library = library;
    connect(ui->addFolder, &QPushButton::clicked, this, [this] { m_library->addFolder(QFileDialog::getExistingDirectoryUrl(window(), tr("Add a folder of photos"))); });
    connect(ui->import_, &QPushButton::clicked, this, [this] { m_library->importFrom(QFileDialog::getExistingDirectoryUrl(window(), tr("Import from a card or folder"))); });
    connect(ui->rescan, &QPushButton::clicked, library, &Library::rescan);
    connect(ui->samples, &QPushButton::clicked, library, &Library::addSamples);
    connect(ui->clearThumbs, &QPushButton::clicked, library, [library] {
        Thumbs::instance()->clear();
        library->clearThumbs();
    });
    for (auto changed : {&Library::photosChanged, &Library::busyChanged, &Library::thumbsChanged})
        connect(library, changed, this, &SettingsPage::refresh);
    connect(library, &Library::foldersChanged, this, &SettingsPage::showFolders);
    showFolders();
    refresh();
}

void SettingsPage::showFolders()
{
    kit::clear(ui->folders->layout());
    const QStringList folders = m_library->folders();
    for (int i = 0; i < folders.size(); ++i) {
        auto row = new QWidget;
        auto line = new QHBoxLayout(row);
        line->setContentsMargins(0, 0, 0, 0);
        auto name = new ElideLabel(folders.at(i), kit::colors().ink);
        name->setElideMode(Qt::ElideMiddle);
        auto remove = new QPushButton(QIcon(QStringLiteral(":/icons/x.svg")), QString());
        remove->setAccessibleName(tr("Take %1 out").arg(folders.at(i)));
        connect(remove, &QPushButton::clicked, m_library, [this, i] { m_library->removeFolder(i); });
        line->addWidget(name, 1);
        line->addWidget(remove);
        ui->folders->layout()->addWidget(row);
    }
    ui->folders->setVisible(!folders.isEmpty());
    refresh();
}

void SettingsPage::refresh()
{
    const bool busy = m_library->busy();
    ui->note->setText(busy ? m_library->busyNote() : m_library->note());
    ui->thumbsNote->setText(m_library->thumbsNote());
    ui->rescan->setEnabled(!busy);
    ui->samples->setEnabled(!busy);
    ui->import_->setEnabled(!busy && !m_library->folders().isEmpty());
}

void SettingsPage::setWide(bool wide)
{
    const int side = em(wide ? 1.5 : 0.75);
    ui->column->setContentsMargins(side, side, side, side);
    ui->title->setFont(kit::font(wide ? 1.4 : 1.25, QFont::Bold));
}
