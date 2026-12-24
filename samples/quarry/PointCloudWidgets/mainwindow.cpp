#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "kit.h"

#include <QFileDialog>
#include <QIcon>
#include <QStyle>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_scan(new Scan(this))
    , m_toast(new Toast(this, kit::colors().button))
{
    ui->setupUi(this);
    // What a form can't say: sizes that follow the font.
    for (QLayout *l : {static_cast<QLayout *>(ui->column), static_cast<QLayout *>(ui->row), static_cast<QLayout *>(ui->sidebarColumn), static_cast<QLayout *>(ui->detailsColumn),
                       static_cast<QLayout *>(ui->brandRow), static_cast<QLayout *>(ui->titleRow), static_cast<QLayout *>(ui->lookRow)})
        l->setContentsMargins(0, 0, 0, 0);
    ui->column->setSpacing(0);
    ui->row->setSpacing(0);
    ui->sidebarColumn->setSpacing(0);
    ui->titles->setSpacing(0);
    ui->centerColumn->setSpacing(em(0.8));
    ui->lookRow->setSpacing(em(1.2));
    ui->lookRow->setAlignment(ui->size, Qt::AlignTop);
    ui->colorColumn->setSpacing(em(0.5));
    ui->lookRow->setStretch(0, 1);
    ui->lookRow->setStretch(1, 1);
    ui->viewColumn->setContentsMargins(1, 1, 1, 1);
    ui->phoneRow->setContentsMargins(em(), em(0.6), em(), em(0.6));
    ui->busyColumn->setContentsMargins(em(), em(0.8), em(), em(0.8));
    ui->busy->setMinimumWidth(em(16));
    ui->details->setFixedWidth(em(19));
    for (QVBoxLayout *l : {ui->stepsColumn, ui->readoutsColumn}) {
        l->setContentsMargins(em(), em(), em(), em());
        l->setSpacing(em(0.9));
    }
    for (Card *card : findChildren<Card *>()) {
        card->setFill(QColor(0x13, 0x1d, 0x2e), QColor(0x1f, 0x2b, 0x3f));
        card->layout()->setContentsMargins(em(), em(0.9), em(), em());
        card->layout()->setSpacing(em(0.6));
        card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    }
    ui->warningCard->setFill(QColor(0x2a, 0x22, 0x10), QColor(0x5c, 0x4a, 0x14));
    kit::setInk(ui->warning, QColor(0xfb, 0xbf, 0x24));
    for (QLabel *icon : {ui->brandIcon, ui->phoneIcon}) {
        icon->setPixmap(QIcon(QStringLiteral(":/icons/app-icon.svg")).pixmap(QSize(em(2.4), em(2.4)), devicePixelRatioF()));
        icon->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }
    ui->brandName->setFont(kit::font(1.1, QFont::Bold));
    ui->phoneName->setFont(kit::font(1, QFont::Bold));
    ui->name->setFont(kit::font(1.5, QFont::Bold));
    for (QLabel *small : {static_cast<QLabel *>(ui->brandTag), static_cast<QLabel *>(ui->phoneSummary), ui->formats, ui->methodNote, ui->noMesh, ui->sourceInfo})
        small->setFont(kit::font(0.8));
    for (QLabel *l : {static_cast<QLabel *>(ui->brandTag), static_cast<QLabel *>(ui->phoneSummary), static_cast<QLabel *>(ui->summary), ui->formats, ui->methodNote, ui->noMesh,
                      ui->sourceInfo, ui->orSample, ui->lookColorLabel, ui->gettingAbout, ui->begin})
        kit::setInk(l, kit::colors().muted);
    ui->cloudReadouts->setEmptyText(tr("Nothing loaded yet."));
    ui->meshReadouts->setEmptyText(tr("No mesh yet."));
    for (Segmented *s : {ui->show, ui->lookShow}) {
        s->setItems({tr("Points"), tr("Mesh"), tr("Both")});
        s->setAccented(true);
    }
    ui->show->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    ui->color->setItems({tr("Theirs"), tr("Height"), tr("Normal"), tr("One color")});
    ui->lookColor->setItems({tr("Theirs"), tr("Height"), tr("Normal"), tr("One")});
    ui->method->setItems({tr("Closed surface"), tr("Terrain")});
    for (Segmented *s : {ui->color, ui->lookColor, ui->method})
        s->setAccented(true);
    ui->tabs->setExpanding(true);
    for (const QString &tab : {tr("Scan"), tr("Clean"), tr("Mesh"), tr("Details")})
        ui->tabs->addTab(tab);
    kit::underline(ui->tabs);
    kit::fingerScroll(ui->steps);
    kit::fingerScroll(ui->readouts);
    kit::letShrink(this);

    // The source.
    connect(ui->open, &QPushButton::clicked, this, &MainWindow::openFile);
    connect(ui->phoneOpen, &QPushButton::clicked, this, &MainWindow::openFile);
    ui->sample->addItems(m_scan->sampleNames());
    ui->sample->setCurrentIndex(-1);
    connect(ui->sample, &QComboBox::activated, this, [this](int i) { m_scan->loadSample(i); });
    connect(m_scan, &Scan::loaded, this, [this] {
        ui->sample->setCurrentIndex(m_scan->sample());
        ui->sourceInfo->setText(m_scan->sourceInfo());
        ui->name->setText(m_scan->sourceName());
        ui->phoneName->setText(m_scan->sourceName());
    });

    // How it's shown: the same choices over the view on a wide window and in a tab on a phone.
    for (Segmented *s : {ui->show, ui->lookShow})
        connect(s, &Segmented::chosen, m_scan, &Scan::setShow);
    for (Segmented *s : {ui->color, ui->lookColor})
        connect(s, &Segmented::chosen, m_scan, &Scan::setColorMode);
    for (SettingSlider *s : {ui->size, ui->lookSize})
        connect(s, &SettingSlider::valueChanged, m_scan, &Scan::setPointScale);
    const QList<QPushButton *> looks{ui->fit, ui->top, ui->front, ui->side, ui->three};
    for (int i = 0; i < looks.size(); ++i)
        connect(looks.at(i), &QPushButton::clicked, m_scan, [this, i] { m_scan->look(i); });
    connect(m_scan, &Scan::settingsChanged, this, &MainWindow::showSettings);

    // The work.
    for (SettingSlider *s : {ui->voxel, ui->outlierK, ui->outlierSd, ui->resolution, ui->smoothing})
        connect(s, &SettingSlider::valueChanged, this, &MainWindow::readSettings);
    connect(ui->method, &Segmented::chosen, this, &MainWindow::readSettings);
    connect(ui->clean, &QPushButton::clicked, m_scan, &Scan::clean);
    connect(ui->undoClean, &QPushButton::clicked, m_scan, &Scan::resetCloud);
    connect(ui->build, &QPushButton::clicked, m_scan, &Scan::buildMesh);
    const QList<QPushButton *> saves{ui->saveStl, ui->saveObj, ui->savePly, ui->savePoints};
    for (int i = 0; i < saves.size(); ++i)
        connect(saves.at(i), &QPushButton::clicked, this, [this, i] { saveAs(i); });
    connect(m_scan, &Scan::busyChanged, this, &MainWindow::showBusy);
    connect(m_scan, &Scan::statsChanged, this, &MainWindow::showStats);
    connect(m_scan, &Scan::toast, this, [this](const QString &text) { m_toast->show(text); });

    connect(ui->tabs, &QTabBar::currentChanged, this, &MainWindow::showTab);
    ui->view->setBackground(QColor(0x0c, 0x14, 0x24));
    m_scan->setView(ui->view);
    showSettings();
    showBusy();
    arrange();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::openFile()
{
    const QUrl file = QFileDialog::getOpenFileUrl(this, tr("Open a point cloud"), {}, tr("Point clouds (*.ply *.xyz *.txt *.csv *.pts *.asc *.pcd *.las *.obj);;All files (*)"));
    m_scan->openFile(file);
}

void MainWindow::saveAs(int kind)
{
    static const char *const kinds[] = {"STL (*.stl)", "OBJ (*.obj)", "PLY (*.ply)", "PLY (*.ply)"};
    m_scan->save(kind, QFileDialog::getSaveFileUrl(this, tr("Save as %1").arg(QLatin1String(kinds[kind], 3)), QUrl(m_scan->suggestedName(kind)), QLatin1String(kinds[kind])));
}

void MainWindow::readSettings()
{
    Scan::Settings s;
    s.voxel = ui->voxel->value();
    s.outlierK = int(ui->outlierK->value());
    s.outlierSd = ui->outlierSd->value();
    s.method = ui->method->current();
    s.resolution = int(ui->resolution->value());
    s.smoothing = int(ui->smoothing->value());
    m_scan->setSettings(s);
    ui->methodNote->setText(s.method == 0 ? tr("A watertight skin from the points' normals (signed distance).")
                                          : tr("A sheet over the ground, from the heights on a grid."));
}

void MainWindow::showSettings()
{
    ui->method->setCurrent(m_scan->settings().method);
    readSettings();
    for (Segmented *s : {ui->show, ui->lookShow})
        s->setCurrent(m_scan->show());
    for (Segmented *s : {ui->color, ui->lookColor})
        s->setCurrent(m_scan->colorMode());
    for (SettingSlider *s : {ui->size, ui->lookSize})
        s->setValue(m_scan->pointScale());
}

void MainWindow::showStats()
{
    ui->cloudReadouts->setReadings(m_scan->cloudStats());
    ui->meshReadouts->setReadings(m_scan->meshStats());
    ui->summary->setText(m_scan->summary());
    ui->phoneSummary->setText(m_scan->hasCloud() ? m_scan->summary() : tr("scans to meshes"));
    ui->warning->setText(m_scan->warning());
    showBusy();
}

void MainWindow::showBusy()
{
    const bool busy = m_scan->busy(), cloud = m_scan->hasCloud(), mesh = m_scan->hasMesh();
    if (busy)
        ui->view->setFocus(); // or it goes on to a field, and the keyboard comes up
    ui->busy->setVisible(busy);
    ui->busyText->setText(m_scan->busyText() + QStringLiteral("…"));
    ui->progress->setValue(int(m_scan->progress() * 1000));
    ui->begin->setVisible(!cloud && !busy);
    for (QPushButton *look : {ui->fit, ui->top, ui->front, ui->side, ui->three})
        look->setVisible(cloud);
    for (QWidget *w : {static_cast<QWidget *>(ui->open), static_cast<QWidget *>(ui->phoneOpen), static_cast<QWidget *>(ui->sample)})
        w->setEnabled(!busy);
    for (QPushButton *b : {ui->clean, ui->build})
        b->setEnabled(cloud && !busy);
    ui->undoClean->setEnabled(m_scan->cleaned() && !busy);
    for (QPushButton *b : {ui->saveStl, ui->saveObj, ui->savePly})
        b->setEnabled(mesh);
    ui->savePoints->setEnabled(cloud);
    ui->noMesh->setVisible(!mesh);
    for (Segmented *s : {ui->show, ui->lookShow})
        s->setEnabled(mesh);
    ui->sourceInfo->setVisible(!m_scan->sourceInfo().isEmpty());
    showTab(ui->tabs->currentIndex());
}

// Which steps the column shows: all of them, or on a phone the picked tab's.
void MainWindow::showTab(int tab)
{
    const bool phone = m_size == Phone;
    ui->brand->setVisible(!phone);
    ui->sourceCard->setVisible(!phone || tab == 0);
    ui->lookCard->setVisible(phone && tab == 0);
    ui->cleanCard->setVisible(!phone || tab == 1);
    ui->meshCard->setVisible(!phone || tab == 2);
    ui->exportCard->setVisible(!phone || tab == 2);
    for (Card *card : {ui->cloudCard, ui->meshReadoutsCard})
        card->setVisible(!phone || tab == 3);
    ui->aboutCard->setVisible(m_size == Wide || (phone && tab == 3));
    ui->warningCard->setVisible(!m_scan->warning().isEmpty() && (!phone || tab == 3));
}

void MainWindow::arrange()
{
    const bool phone = m_size == Phone;
    ui->phoneBar->setVisible(phone);
    ui->tabs->setVisible(phone);
    ui->titleBar->setVisible(!phone);
    ui->lookBar->setVisible(!phone);
    ui->details->setVisible(m_size == Wide);
    // The readouts: at the right, or after the steps.
    QVBoxLayout *column = m_size == Wide ? ui->readoutsColumn : ui->stepsColumn;
    if (column->indexOf(ui->cloudCard) < 0) {
        int at = column->count() - 1; // before the spacer
        for (Card *card : {ui->cloudCard, ui->meshReadoutsCard, ui->warningCard, ui->aboutCard})
            column->insertWidget(at++, card);
    }
    // The view: beside the steps, or over them.
    ui->row->setDirection(phone ? QBoxLayout::BottomToTop : QBoxLayout::LeftToRight);
    ui->row->setStretch(0, phone ? 1 : 0);
    ui->row->setStretch(1, phone ? 0 : 1);
    ui->sidebar->setMinimumWidth(phone ? 0 : em(21));
    ui->sidebar->setMaximumWidth(phone ? QWIDGETSIZE_MAX : em(21));
    ui->center->setMinimumHeight(phone ? qMax(em(14), height() * 45 / 100) : 0);
    ui->center->setMaximumHeight(phone ? qMax(em(14), height() * 45 / 100) : QWIDGETSIZE_MAX);
    const int margin = phone ? 0 : em(1.2);
    ui->centerColumn->setContentsMargins(margin, margin, margin, margin);
    ui->viewBox->setProperty("phone", phone);
    ui->viewBox->style()->polish(ui->viewBox);
    showTab(ui->tabs->currentIndex());
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    const Size size = width() < em(44) ? Phone : width() < em(70) ? Medium : Wide;
    if (size != m_size || size == Phone) { // on a phone the view's height follows the window's
        m_size = size;
        arrange();
    }
    QMainWindow::resizeEvent(event);
}
