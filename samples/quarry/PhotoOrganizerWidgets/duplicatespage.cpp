#include "duplicatespage.h"
#include "ui_duplicatespage.h"

#include "kit.h"
#include "library.h"
#include "photoviews.h"
#include "thumbs.h"

using kit::em;

DuplicatesPage::DuplicatesPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::DuplicatesPage)
    , m_copies(new ItemModel(this))
{
    ui->setupUi(this);
    ui->titles->setSpacing(0);
    ui->head->setStretch(0, 1);
    ui->column->setSpacing(em(0.8));
    ui->cardColumn->setContentsMargins(1, 1, 1, 1);
    ui->note->setFont(kit::font(0.8));
    kit::setInk(ui->note, kit::colors().muted);
    kit::setInk(ui->empty, kit::colors().muted);
    ui->empty->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    ui->copies->setModel(m_copies);
    ui->copies->setSelectionMode(QListView::NoSelection);
    ui->copies->setVerticalScrollMode(QListView::ScrollPerPixel);
    kit::fingerScroll(ui->copies);
    connect(Thumbs::instance(), &Thumbs::ready, ui->copies->viewport(), qOverload<>(&QWidget::update));
}

DuplicatesPage::~DuplicatesPage()
{
    delete ui;
}

void DuplicatesPage::setLibrary(Library *library)
{
    m_library = library;
    auto delegate = new CopyDelegate(ui->copies);
    delegate->setLibrary(library);
    ui->copies->setItemDelegate(delegate);
    connect(ui->look, &QPushButton::clicked, library, &Library::findDuplicates);
    connect(ui->remove, &QPushButton::clicked, library, &Library::trashDuplicates);
    connect(ui->copies, &QListView::clicked, library, [library](const QModelIndex &i) {
        library->setKeep(i.row(), !i.data(Qt::UserRole).toMap().value(QStringLiteral("keep")).toBool());
    });
    connect(library, &Library::dupsChanged, this, &DuplicatesPage::refresh);
    refresh();
}

void DuplicatesPage::refresh()
{
    const QVariantList copies = m_library->dups();
    const bool busy = m_library->dupsBusy();
    m_copies->setItems(copies);
    ui->copies->setVisible(!copies.isEmpty());
    ui->empty->setVisible(copies.isEmpty());
    ui->empty->setText(busy ? tr("Comparing files…") : tr("Nothing to show yet."));
    ui->remove->setVisible(!copies.isEmpty());
    ui->look->setEnabled(!busy);
    ui->look->setText(busy ? tr("Looking…") : m_wide ? tr("Look for copies") : tr("Look"));
    ui->note->setText(m_library->dupsNote().isEmpty() ? tr("Look for files that are the same photo.") : m_library->dupsNote());
}

void DuplicatesPage::setWide(bool wide)
{
    m_wide = wide;
    const int side = em(wide ? 1.5 : 0.75);
    ui->column->setContentsMargins(side, side, side, side);
    ui->title->setFont(kit::font(wide ? 1.4 : 1.25, QFont::Bold));
    refresh();
}
