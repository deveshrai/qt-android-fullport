#include "albumspage.h"
#include "ui_albumspage.h"

#include "kit.h"
#include "library.h"

using kit::em;

AlbumsPage::AlbumsPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::AlbumsPage)
    , m_albums(new ItemModel(this))
{
    ui->setupUi(this);
    ui->titles->setSpacing(0);
    ui->head->setStretch(0, 1);
    ui->column->setSpacing(em(0.8));
    for (QLabel *l : {static_cast<QLabel *>(ui->note), ui->hint}) {
        l->setFont(kit::font(0.8));
        kit::setInk(l, kit::colors().muted);
    }
    ui->tiles->setModel(m_albums);
    connect(ui->tiles, &QListView::clicked, this, [this](const QModelIndex &i) { emit opened(i.row()); });
}

AlbumsPage::~AlbumsPage()
{
    delete ui;
}

void AlbumsPage::setLibrary(Library *library)
{
    m_library = library;
    connect(library, &Library::revisionChanged, this, &AlbumsPage::refresh);
    connect(library, &Library::photosChanged, this, &AlbumsPage::refresh);
    refresh();
}

void AlbumsPage::refresh()
{
    const QVariantList albums = m_library->albums();
    m_albums->setItems(albums);
    ui->note->setText((albums.size() == 2 ? tr("1 album") : tr("%1 albums").arg(albums.size() - 1)) + tr(", and your favorites"));
}

void AlbumsPage::setWide(bool wide)
{
    const int side = em(wide ? 1.5 : 0.75);
    ui->column->setContentsMargins(side, side, side, side);
    ui->title->setFont(kit::font(wide ? 1.4 : 1.25, QFont::Bold));
    ui->tiles->setWide(wide);
}
