#include "librarypage.h"
#include "ui_librarypage.h"

#include "kit.h"
#include "library.h"

#include <QFileDialog>

using kit::em;

LibraryPage::LibraryPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LibraryPage)
{
    ui->setupUi(this);
    ui->column->setSpacing(em(0.6));
    ui->titles->setSpacing(0);
    ui->head->setSpacing(em(0.5));
    ui->head->setStretch(1, 1);
    ui->note->setFont(kit::font(0.8));
    kit::setInk(ui->note, kit::colors().muted);
    kit::setInk(ui->emptyText, kit::colors().muted);
    ui->empty->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    connect(ui->grid, &PhotoGrid::opened, this, &LibraryPage::opened);
}

LibraryPage::~LibraryPage()
{
    delete ui;
}

void LibraryPage::setLibrary(Library *library)
{
    m_library = library;
    ui->grid->setLibrary(library);
    connect(ui->back, &QPushButton::clicked, library, [library] { library->setScope(-1); });
    connect(ui->select, &QPushButton::clicked, library, &Library::startPicking);
    connect(ui->done, &QPushButton::clicked, library, &Library::stopPicking);
    connect(ui->import_, &QPushButton::clicked, this, &LibraryPage::importPhotos);
    connect(ui->addFolder, &QPushButton::clicked, this, &LibraryPage::addFolder);
    connect(ui->samples, &QPushButton::clicked, library, &Library::addSamples);
    connect(ui->add, &QPushButton::clicked, this, [this] { emit albumWanted(m_library->picked()); });
    connect(ui->takeOut, &QPushButton::clicked, this, [this] {
        const int n = m_library->takeOut(m_library->picked());
        m_library->stopPicking();
        emit toast(tr("Took out %1").arg(Library::photoCount(n)));
    });
    connect(ui->remove, &QPushButton::clicked, this, [this] {
        if (!m_armed) {
            arm(true);
            return;
        }
        const int n = m_library->trash(m_library->picked());
        m_library->stopPicking();
        emit toast(tr("Moved %1 to the trash").arg(Library::photoCount(n)));
    });
    for (auto changed : {&Library::photosChanged, &Library::scopeChanged, &Library::busyChanged, &Library::pickedChanged})
        connect(library, changed, this, &LibraryPage::refresh);
    refresh();
}

void LibraryPage::importPhotos() { m_library->importFrom(QFileDialog::getExistingDirectoryUrl(window(), tr("Import from a card or folder"))); }
void LibraryPage::addFolder() { m_library->addFolder(QFileDialog::getExistingDirectoryUrl(window(), tr("Add a folder of photos"))); }

void LibraryPage::arm(bool armed)
{
    m_armed = armed;
    ui->remove->setText(armed ? tr("Press again") : m_wide ? tr("Delete") : QString());
}

void LibraryPage::refresh()
{
    const bool scoped = m_library->scope() >= 0, picking = m_library->picking(), any = m_library->pickedCount() > 0, photos = m_library->scopeCount() > 0;
    arm(false);
    ui->title->setText(m_library->title());
    ui->note->setText(m_library->busy() ? m_library->busyNote()
                      : picking         ? any ? tr("%1 picked").arg(m_library->pickedCount()) : tr("Tap photos to pick them")
                      : scoped          ? Library::photoCount(m_library->scopeCount())
                                        : m_library->note());
    ui->back->setVisible(scoped);
    ui->select->setVisible(!picking && photos);
    ui->import_->setVisible(!picking && !scoped);
    ui->takeOut->setVisible(picking && scoped);
    for (QPushButton *b : {ui->add, ui->remove, ui->done})
        b->setVisible(picking);
    for (QPushButton *b : {ui->add, ui->remove, ui->takeOut})
        b->setEnabled(any);
    ui->grid->setVisible(photos || m_library->busy());
    ui->empty->setVisible(!photos && !m_library->busy());
    ui->emptyText->setText(scoped ? tr("Nothing here yet: add photos from the library (Select, then Add to album).") : tr("No photos yet. Add a folder of photos, or try the sample photos."));
    ui->addFolder->setVisible(!scoped);
    ui->samples->setVisible(!scoped);
}

void LibraryPage::setWide(bool wide)
{
    m_wide = wide;
    const int side = em(wide ? 1.5 : 0.75);
    ui->column->setContentsMargins(side, side, side, 0);
    ui->title->setFont(kit::font(wide ? 1.4 : 1.25, QFont::Bold));
    // On a phone, the icons alone.
    ui->select->setText(wide ? tr("Select") : QString());
    ui->import_->setText(wide ? tr("Import") : QString());
    ui->add->setText(wide ? tr("Add to album") : QString());
    ui->takeOut->setText(wide ? tr("Take out") : QString());
    arm(false);
    ui->grid->setWide(wide);
}
