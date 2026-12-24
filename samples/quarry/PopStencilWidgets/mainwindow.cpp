#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "kit.h"

#include <QFileDialog>
#include <QSignalBlocker>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_studio(new Studio(this))
    , m_toast(new Toast(this, QColor(0x2c, 0x2b, 0x33)))
{
    ui->setupUi(this);
    // What a form can't say: sizes that follow the font.
    for (QLayout *l : {static_cast<QLayout *>(ui->column), static_cast<QLayout *>(ui->row), static_cast<QLayout *>(ui->sidebarColumn), static_cast<QLayout *>(ui->brandColumn),
                       static_cast<QLayout *>(ui->stylesGrid), static_cast<QLayout *>(ui->exportsRow)})
        l->setContentsMargins(0, 0, 0, 0);
    ui->column->setSpacing(0);
    ui->row->setSpacing(0);
    ui->brandColumn->setSpacing(em(0.8));
    ui->brandRow->setSpacing(em(0.8));
    ui->brandNames->setSpacing(0);
    ui->phoneNames->setSpacing(0);
    ui->stylesGrid->setSpacing(em(0.6));
    ui->exportsRow->setSpacing(em(0.8));
    ui->topRow->setSpacing(em());
    ui->bottomRow->setSpacing(em());
    ui->modelRow->setContentsMargins(0, em(1.2), 0, 0);
    ui->phoneRow->setContentsMargins(em(), em(0.7), em(), em(0.7));
    ui->exportBarRow->setContentsMargins(em(0.8), em(0.8), em(0.8), em(0.8));
    ui->previewGrid->setContentsMargins(1, 1, 1, 1);
    ui->welcomeColumn->setSpacing(em());
    const std::pair<QLabel *, qreal> logos[] = {{ui->logo, 2.8}, {ui->phoneLogo, 2.2}, {ui->welcomeLogo, 4}};
    for (const auto &[logo, side] : logos) {
        logo->setFixedSize(em(side), em(side));
        logo->setFont(kit::font(side * 0.5));
    }
    ui->brandName->setFont(kit::font(1.5, QFont::Bold));
    ui->phoneName->setFont(kit::font(1.15, QFont::Bold));
    ui->welcomeTitle->setFont(kit::font(1.4, QFont::Bold));
    ui->phoneFile->setFont(kit::font(0.85));
    ui->modelStatus->setFont(kit::font(0.85));
    ui->fileName->setElideMode(Qt::ElideMiddle);
    ui->phoneFile->setElideMode(Qt::ElideMiddle);
    for (QLabel *l : {ui->brandNote, static_cast<QLabel *>(ui->fileName), static_cast<QLabel *>(ui->phoneFile), ui->fine, ui->bold, ui->modelStatus, ui->welcomeText, ui->info})
        kit::setInk(l, kit::colors().muted);
    ui->info->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto cover = new BusyCover(ui->previewBox);
    ui->previewGrid->addWidget(cover, 0, 0); // over the picture

    ui->views->setItems({tr("Original"), tr("Subject"), tr("Pop art"), tr("Stencils")});
    ui->tones->setItems({QStringLiteral("2"), QStringLiteral("3"), QStringLiteral("4"), QStringLiteral("5")});
    ui->arrangement->setItems({tr("Single"), tr("2 × 2 grid")});
    for (Segmented *s : {ui->views, ui->tones, ui->arrangement})
        s->setAccented(true);
    for (const QString &view : {tr("Original"), tr("Subject"), tr("Pop art"), tr("Stencils")})
        ui->viewTabs->addTab(view);
    kit::underline(ui->viewTabs);
    ui->viewTabs->setExpanding(true);
    kit::fingerScroll(ui->settings);
    kit::letShrink(this);

    ui->picture->setStudio(m_studio);
    ui->stencils->setStudio(m_studio);
    connect(ui->open, &QPushButton::clicked, this, &MainWindow::openPicture);
    connect(ui->phoneOpen, &QPushButton::clicked, this, &MainWindow::openPicture);
    connect(ui->openSample, &QPushButton::clicked, m_studio, &Studio::openSample);
    connect(ui->views, &Segmented::chosen, m_studio, &Studio::setView);
    connect(ui->viewTabs, &QTabBar::currentChanged, m_studio, &Studio::setView);
    const QList<PaletteButton *> palettes = styles();
    for (int i = 0; i < palettes.size(); ++i) {
        palettes.at(i)->setColors(Pop::Palettes[i]);
        connect(palettes.at(i), &PaletteButton::clicked, m_studio, [this, i] { m_studio->setPalette(i); });
    }
    connect(ui->tones, &Segmented::chosen, m_studio, [this](int i) { m_studio->setTones(i + 2); });
    connect(ui->cutOut, &Switch::toggled, m_studio, &Studio::setCutOut);
    connect(ui->sensitivity, &QSlider::valueChanged, m_studio, [this](int v) { m_studio->setSensitivity(v / 100.0); });
    connect(ui->auto_, &QPushButton::clicked, m_studio, &Studio::autoSensitivity);
    connect(ui->detail, &QSlider::valueChanged, m_studio, [this](int v) { m_studio->setDetail(v / 10.0); });
    connect(ui->arrangement, &Segmented::chosen, m_studio, [this](int i) { m_studio->setGrid(i == 1); });
    connect(ui->exportSvg, &QPushButton::clicked, this, [this] {
        const QUrl file = QFileDialog::getSaveFileUrl(this, tr("Export SVG"), QUrl(m_studio->suggestedName()), tr("SVG pictures (*.svg)"));
        if (!file.isEmpty())
            m_studio->exportSvg(file);
    });
    connect(ui->exportStencils, &QPushButton::clicked, this, [this] {
        const QUrl folder = QFileDialog::getExistingDirectoryUrl(this, tr("Export stencils into a folder"));
        if (!folder.isEmpty())
            m_studio->exportStencils(folder);
    });

    connect(m_studio, &Studio::settingsChanged, this, &MainWindow::showSettings);
    connect(m_studio, &Studio::pictureChanged, this, &MainWindow::showPicture);
    connect(m_studio, &Studio::modelChanged, this, &MainWindow::showPicture);
    connect(m_studio, &Studio::madeChanged, this, &MainWindow::showMade);
    connect(m_studio, &Studio::busyChanged, this, [this, cover] {
        cover->show(m_studio->busyText(), m_studio->hasPicture());
        showPicture();
    });
    connect(m_studio, &Studio::message, this, [this](const QString &text) { m_toast->show(text); });
    showSettings();
    showPicture();
    showMade();
    arrange();
}

MainWindow::~MainWindow()
{
    delete ui;
}

QList<PaletteButton *> MainWindow::styles() const { return {ui->style0, ui->style1, ui->style2, ui->style3, ui->style4, ui->style5}; }

void MainWindow::openPicture()
{
    m_studio->open(QFileDialog::getOpenFileUrl(this, tr("Open a picture"), {}, tr("Pictures (*.jpg *.jpeg *.png *.webp *.bmp *.gif);;All files (*)")));
}

void MainWindow::showSettings()
{
    const QSignalBlocker tabs(ui->viewTabs), cutOut(ui->cutOut), sensitivity(ui->sensitivity), detail(ui->detail);
    ui->views->setCurrent(m_studio->view());
    ui->viewTabs->setCurrentIndex(m_studio->view());
    styles().at(m_studio->palette())->setChecked(true);
    ui->tones->setCurrent(m_studio->tones() - 2);
    ui->cutOut->setChecked(m_studio->cutOut());
    ui->sensitivity->setValue(qRound(m_studio->sensitivity() * 100));
    ui->sensitivity->setEnabled(m_studio->cutOut());
    ui->detail->setValue(qRound(m_studio->detail() * 10));
    ui->arrangement->setCurrent(m_studio->grid() ? 1 : 0);
    showPicture();
}

void MainWindow::showPicture()
{
    const bool picture = m_studio->hasPicture();
    ui->fileName->setText(picture ? m_studio->fileName() : tr("No picture yet"));
    ui->phoneFile->setText(picture ? m_studio->fileName() : tr("Photo → pop art → stencil"));
    ui->previews->setCurrentWidget(!picture ? ui->welcome : m_studio->view() == 3 ? static_cast<QWidget *>(ui->stencils) : ui->picture);
    ui->modelDot->setColor(m_studio->modelReady() ? QColor(0x3d, 0xdc, 0x97) : QColor(0xff, 0xb3, 0x47));
    ui->modelStatus->setText(m_studio->modelStatus());
    ui->auto_->setEnabled(m_studio->cutOut() && m_studio->modelReady() && picture);
}

void MainWindow::showMade()
{
    const bool any = !m_studio->layers().isEmpty();
    ui->info->setText(m_studio->info());
    ui->exportSvg->setEnabled(any);
    ui->exportStencils->setEnabled(any);
}

void MainWindow::arrange()
{
    const bool phone = m_size == Phone, wide = m_size == Wide;
    ui->phoneBar->setVisible(phone);
    ui->exportBar->setVisible(phone);
    ui->brand->setVisible(!phone);
    ui->views->setVisible(!phone);
    ui->viewTabs->setVisible(phone);
    // The exports and how it came out: beside the views, under the picture, or along the bottom.
    (wide ? ui->topRow : ui->bottomRow)->addWidget(ui->info, 1);
    (wide ? ui->topRow : phone ? ui->exportBarRow : ui->bottomRow)->addWidget(ui->exports, phone ? 1 : 0);
    ui->info->setAlignment(wide ? Qt::AlignRight | Qt::AlignVCenter : Qt::AlignLeft | Qt::AlignVCenter);
    for (QPushButton *b : {ui->exportStencils, ui->exportSvg})
        b->setSizePolicy(phone ? QSizePolicy::Expanding : QSizePolicy::Preferred, QSizePolicy::Fixed);
    ui->views->setMaximumWidth(wide ? em(30) : QWIDGETSIZE_MAX);
    // The picture: beside the settings, or over them.
    ui->row->setDirection(phone ? QBoxLayout::BottomToTop : QBoxLayout::LeftToRight);
    ui->row->setStretch(0, phone ? 1 : 0);
    ui->row->setStretch(1, phone ? 0 : 1);
    ui->sidebar->setMinimumWidth(phone ? 0 : em(21));
    ui->sidebar->setMaximumWidth(phone ? QWIDGETSIZE_MAX : em(21));
    const int side = em(phone ? 1 : 1.4);
    ui->settingsColumn->setContentsMargins(side, phone ? em(0.4) : side, side, side);
    ui->settingsColumn->setSpacing(em(0.6));
    const int high = qMax(em(19), height() * 48 / 100);
    ui->center->setMinimumHeight(phone ? high : 0);
    ui->center->setMaximumHeight(phone ? high : QWIDGETSIZE_MAX);
    const int margin = em(phone ? 1 : 1.6);
    ui->centerColumn->setContentsMargins(margin, phone ? 0 : margin, margin, phone ? em(0.4) : margin);
    ui->centerColumn->setSpacing(em(phone ? 0.6 : 1.2));
    ui->welcomeColumn->setContentsMargins(em(), 0, em(), 0);
    m_toast->setBottom(phone ? em(4.4) : 0);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    const Size size = width() < em(44) ? Phone : width() < em(84) ? Medium : Wide;
    if (size != m_size || size == Phone) { // on a phone the picture's height follows the window's
        m_size = size;
        arrange();
    }
    QMainWindow::resizeEvent(event);
}
