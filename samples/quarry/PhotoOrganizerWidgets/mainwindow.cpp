#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "albumpicker.h"
#include "kit.h"

#include <QKeyEvent>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_library(new Library(this))
    , m_picker(new AlbumPicker(this))
    , m_toast(new Toast(this, kit::colors().ink))
{
    ui->setupUi(this);
    ui->grid->setContentsMargins(0, 0, 0, 0);
    ui->grid->setSpacing(0);
    ui->grid->setColumnStretch(1, 1);
    ui->grid->setRowStretch(0, 1);
    ui->sidebar->setFixedWidth(em(13));
    ui->sidebarColumn->setContentsMargins(em(0.75), em(0.75), em(0.75), em(0.75));
    ui->sidebarColumn->setSpacing(em(0.25));
    ui->brandRow->setContentsMargins(0, 0, 0, em(0.8));
    ui->brandNames->setSpacing(0);
    ui->brandRow->setStretch(1, 1);
    ui->logo->setPixmap(QIcon(QStringLiteral(":/icons/app-icon.svg")).pixmap(QSize(em(2), em(2)), devicePixelRatioF()));
    ui->brand->setFont(kit::font(1, QFont::Bold));
    ui->brandNote->setFont(kit::font(0.75));
    kit::setInk(ui->brandNote, kit::colors().muted);
    kit::letShrink(this);

    const QList<QPushButton *> pages{ui->navLibrary, ui->navAlbums, ui->navDuplicates, ui->navSettings};
    for (int i = 0; i < pages.size(); ++i) {
        pages.at(i)->setIconSize({em(1.15), em(1.15)});
        connect(pages.at(i), &QPushButton::clicked, this, [this, i] { pickPage(i); });
    }
    ui->nav->addPage(QStringLiteral("🖼️"), tr("Library"));
    ui->nav->addPage(QStringLiteral("📔"), tr("Albums"));
    ui->nav->addPage(QStringLiteral("👯"), tr("Duplicates"));
    ui->nav->addPage(QStringLiteral("⚙️"), tr("Settings"));
    ui->nav->setRail(false);
    connect(ui->nav, &NavPane::picked, this, &MainWindow::pickPage);

    ui->library->setLibrary(m_library);
    ui->albums->setLibrary(m_library);
    ui->duplicates->setLibrary(m_library);
    ui->settings->setLibrary(m_library);
    ui->viewer->setLibrary(m_library);
    auto say = [this](const QString &text) { m_toast->show(text); };
    auto pick = [this](const QVariantList &ids) { m_picker->ask(m_library, ids); };
    connect(m_library, &Library::toast, this, say);
    connect(m_library, &Library::photosChanged, this, [this] { ui->brandNote->setText(m_library->note()); });
    connect(m_picker, &AlbumPicker::added, this, say);
    connect(ui->library, &LibraryPage::toast, this, say);
    connect(ui->library, &LibraryPage::albumWanted, this, pick);
    connect(ui->library, &LibraryPage::opened, this, [this](int id) { openPhoto(id); });
    connect(ui->albums, &AlbumsPage::opened, this, &MainWindow::openAlbum);
    connect(ui->viewer, &Viewer::toast, this, say);
    connect(ui->viewer, &Viewer::albumWanted, this, pick);
    connect(ui->viewer, &Viewer::closed, this, &MainWindow::closeViewer);
    ui->brandNote->setText(m_library->note());
    ui->navLibrary->setChecked(true);
    arrange();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(int page)
{
    ui->pages->setCurrentIndex(page);
    ui->nav->setCurrent(page);
    const QList<QPushButton *> pages{ui->navLibrary, ui->navAlbums, ui->navDuplicates, ui->navSettings};
    pages.at(page)->setChecked(true);
}

void MainWindow::pickPage(int page)
{
    if (page == Photos)
        m_library->setScope(-1);
    showPage(page);
}

void MainWindow::openAlbum(int album)
{
    m_library->setScope(album);
    showPage(Photos);
}

void MainWindow::openPhoto(int id, bool details)
{
    if (id < 0)
        return;
    ui->centralwidget->setCurrentWidget(ui->viewer);
    ui->viewer->showPhoto(id, details || m_wide);
}

void MainWindow::closeViewer() { ui->centralwidget->setCurrentWidget(ui->organizer); }

// Android's Back: out of the viewer, out of picking, out of an album, then to the first page.
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() != Qt::Key_Back) {
        QMainWindow::keyPressEvent(event);
        return;
    }
    if (ui->centralwidget->currentWidget() == ui->viewer)
        closeViewer();
    else if (m_library->picking())
        m_library->stopPicking();
    else if (ui->pages->currentIndex() == Photos && m_library->scope() >= 0)
        openAlbum(-1), showPage(Albums);
    else if (ui->pages->currentIndex() != Photos)
        showPage(Photos);
    else
        QMainWindow::keyPressEvent(event); // and Android puts the app away
}

void MainWindow::arrange()
{
    ui->sidebar->setVisible(m_wide);
    ui->nav->setVisible(!m_wide);
    ui->library->setWide(m_wide);
    ui->albums->setWide(m_wide);
    ui->duplicates->setWide(m_wide);
    ui->settings->setWide(m_wide);
    ui->viewer->setWide(m_wide);
    m_toast->setBottom(m_wide ? 0 : em(4));
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    if (const bool wide = width() >= em(40); wide != m_wide) {
        m_wide = wide;
        arrange();
    }
    QMainWindow::resizeEvent(event);
}
