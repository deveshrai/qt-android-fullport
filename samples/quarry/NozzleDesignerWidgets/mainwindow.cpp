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
    , m_designer(new Designer(this))
    , m_toast(new Toast(this, kit::colors().button))
{
    ui->setupUi(this);
    // What a form can't say: sizes that follow the font.
    for (QLayout *l : {static_cast<QLayout *>(ui->column), static_cast<QLayout *>(ui->row), static_cast<QLayout *>(ui->sidebarColumn), static_cast<QLayout *>(ui->detailsColumn),
                       static_cast<QLayout *>(ui->brandRow), static_cast<QLayout *>(ui->titleRow), static_cast<QLayout *>(ui->profileColumn), static_cast<QLayout *>(ui->exportsGrid),
                       static_cast<QLayout *>(ui->exportNoteColumn)})
        l->setContentsMargins(0, 0, 0, 0);
    ui->column->setSpacing(0);
    ui->row->setSpacing(0);
    ui->sidebarColumn->setSpacing(0);
    ui->centerColumn->setSpacing(em(0.6));
    ui->viewColumn->setContentsMargins(1, 1, 1, 1);
    ui->modelColumn->setContentsMargins(0, 0, 0, em(0.6));
    ui->flowColumn->setContentsMargins(em(0.8), em(0.8), em(0.8), em(0.8));
    ui->phoneRow->setContentsMargins(em(), em(0.6), em(), em(0.6));
    ui->details->setFixedWidth(em(20));
    for (QVBoxLayout *l : {ui->inputsColumn, ui->readoutsColumn}) {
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
    ui->title->setFont(kit::font(1.5, QFont::Bold));
    for (QLabel *l : {static_cast<QLabel *>(ui->brandTag), static_cast<QLabel *>(ui->phoneSummary), ui->propellantInfo, ui->modelHint, ui->exportText}) {
        l->setFont(kit::font(0.8));
        kit::setInk(l, kit::colors().muted);
    }
    kit::setInk(ui->summary, kit::colors().muted);
    ui->modelHint->setAlignment(Qt::AlignCenter);

    // The curves' colors, side by side as far as they fit.
    auto legend = new FlowLayout(em(1.2), em(0.2));
    ui->legend->setLayout(legend);
    const std::pair<QString, QColor> curves[] = {{tr("Mach number"), QColor(0x38, 0xbd, 0xf8)}, {tr("Pressure / chamber"), QColor(0xf9, 0x73, 0x16)}, {tr("Temperature / chamber"), QColor(0xa7, 0x8b, 0xfa)}};
    for (const auto &[name, color] : curves) {
        auto key = new QWidget;
        auto row = new QHBoxLayout(key);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(em(0.4));
        auto dot = new Dot;
        dot->setColor(color);
        row->addWidget(dot);
        row->addWidget(kit::label(name, kit::colors().muted, 0.8));
        legend->addWidget(key);
    }

    // The inputs.
    ui->propellant->addItems(m_designer->propellants());
    ui->material->addItems(m_designer->materials());
    ui->sizeMode->setItems({tr("Set the thrust"), tr("Set the throat")});
    ui->expansionMode->setItems({tr("Best for altitude"), tr("Set the ratio")});
    ui->contour->setItems({tr("Bell (Rao, 80%)"), tr("Cone (15°)")});
    for (Segmented *s : {ui->sizeMode, ui->expansionMode, ui->contour}) {
        s->setAccented(true);
        connect(s, &Segmented::chosen, this, &MainWindow::readInputs);
    }
    for (QComboBox *box : {ui->propellant, ui->material})
        connect(box, &QComboBox::currentIndexChanged, this, &MainWindow::readInputs);
    for (SettingSlider *s : ui->sidebar->findChildren<SettingSlider *>())
        connect(s, &SettingSlider::valueChanged, this, &MainWindow::readInputs);

    // The views.
    for (const QString &view : {tr("Profile"), tr("3D"), tr("Flow")})
        ui->viewTabs->addTab(view);
    ui->phoneViews->setItems({tr("Profile"), tr("3D"), tr("Flow")});
    ui->phoneViews->setAccented(true);
    kit::underline(ui->viewTabs);
    connect(ui->viewTabs, &QTabBar::currentChanged, this, &MainWindow::showView);
    connect(ui->phoneViews, &Segmented::chosen, this, &MainWindow::showView);
    ui->views->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->viewBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->flow->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->modelHint->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    // The exports.
    connect(ui->saveStl, &QPushButton::clicked, this, [this] { saveAs(QStringLiteral("stl")); });
    connect(ui->saveStep, &QPushButton::clicked, this, [this] { saveAs(QStringLiteral("step")); });
    connect(ui->saveCsv, &QPushButton::clicked, this, [this] { saveAs(QStringLiteral("csv")); });
    connect(ui->resetView, &QPushButton::clicked, this, [this] {
        showView(1);
        m_designer->resetView();
    });

    for (const QString &tab : {tr("Design"), tr("Results"), tr("Export")})
        ui->tabs->addTab(tab);
    kit::underline(ui->tabs);
    connect(ui->tabs, &QTabBar::currentChanged, this, &MainWindow::showTab);
    connect(m_designer, &Designer::designChanged, this, &MainWindow::showDesign);
    connect(m_designer, &Designer::toast, this, [this](const QString &text) { m_toast->show(text); });
    kit::fingerScroll(ui->inputs);
    kit::fingerScroll(ui->readouts);
    kit::letShrink(this);

    ui->view->setBackground(QColor(0x0c, 0x14, 0x23));
    m_designer->setView(ui->view);
    m_designer->resetView();
    setInputs(m_designer->inputs());
    arrange();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setInputs(const Designer::Inputs &in)
{
    m_filling = true;
    ui->propellant->setCurrentIndex(in.propellant);
    ui->pressure->setValue(in.pressure);
    ui->contraction->setValue(in.contraction);
    ui->lstar->setValue(in.lstar);
    ui->sizeMode->setCurrent(in.sizeMode);
    ui->thrust->setValue(in.thrust);
    ui->throat->setValue(in.throat);
    ui->altitude->setValue(in.altitude);
    ui->expansionMode->setCurrent(in.expansionMode);
    ui->expansion->setValue(in.expansion);
    ui->contour->setCurrent(in.contour);
    ui->material->setCurrentIndex(in.material);
    ui->safety->setValue(in.safety);
    ui->cluster->setValue(in.cluster);
    ui->gap->setValue(in.gap);
    m_filling = false;
    readInputs();
}

void MainWindow::readInputs()
{
    if (m_filling)
        return;
    Designer::Inputs in;
    in.propellant = ui->propellant->currentIndex();
    in.pressure = ui->pressure->value();
    in.contraction = ui->contraction->value();
    in.lstar = ui->lstar->value();
    in.sizeMode = ui->sizeMode->current();
    in.thrust = ui->thrust->value();
    in.throat = ui->throat->value();
    in.altitude = ui->altitude->value();
    in.expansionMode = ui->expansionMode->current();
    in.expansion = ui->expansion->value();
    in.contour = ui->contour->current();
    in.material = ui->material->currentIndex();
    in.safety = ui->safety->value();
    in.cluster = int(ui->cluster->value());
    in.gap = ui->gap->value();
    ui->thrust->setVisible(in.sizeMode == 0);
    ui->throat->setVisible(in.sizeMode == 1);
    ui->expansion->setVisible(in.expansionMode == 1);
    m_designer->setInputs(in);
}

void MainWindow::showDesign()
{
    ui->summary->setText(m_designer->summary());
    ui->phoneSummary->setText(m_designer->summary());
    ui->propellantInfo->setText(m_designer->propellantInfo());
    ui->profile->setDesign(m_designer->design());
    ui->flow->setDesign(m_designer->design());
    ui->performance->setReadings(m_designer->performance());
    ui->geometry->setReadings(m_designer->geometry());
    ui->mass->setReadings(m_designer->structure());
    ui->warning->setText(m_designer->warning());
    showTab(ui->tabs->currentIndex());
}

void MainWindow::showView(int view)
{
    ui->views->setCurrentIndex(view);
    ui->viewTabs->setCurrentIndex(view);
    ui->phoneViews->setCurrent(view);
}

void MainWindow::saveAs(const QString &kind)
{
    const QString name = kind.toUpper();
    m_designer->save(kind, QFileDialog::getSaveFileUrl(this, tr("Export %1").arg(name), QUrl(m_designer->suggestedName(kind)), QStringLiteral("%1 (*.%2)").arg(name, kind)));
}

// What the column shows: everything, or on a phone the picked tab's.
void MainWindow::showTab(int tab)
{
    const bool phone = m_size == Phone;
    ui->brand->setVisible(!phone);
    for (Card *card : {ui->propellantCard, ui->chamberCard, ui->sizeCard, ui->expansionCard, ui->contourCard, ui->structureCard, ui->clusterCard})
        card->setVisible(!phone || tab == 0);
    for (Card *card : {ui->performanceCard, ui->geometryCard, ui->massCard})
        card->setVisible(!phone || tab == 1);
    ui->warningCard->setVisible(!m_designer->warning().isEmpty() && (!phone || tab == 1));
    ui->exports->setVisible(!phone || tab == 2);
    ui->exportNote->setVisible(phone && tab == 2);
}

void MainWindow::arrange()
{
    const bool phone = m_size == Phone;
    ui->phoneBar->setVisible(phone);
    ui->tabs->setVisible(phone);
    ui->phoneViews->setVisible(phone);
    ui->titleBar->setVisible(!phone);
    ui->summary->setVisible(!phone);
    ui->details->setVisible(m_size == Wide);
    // The readouts: at the right, or after the inputs. The exports: under the nozzle, or in a tab.
    QVBoxLayout *column = m_size == Wide ? ui->readoutsColumn : ui->inputsColumn;
    int at = column->count() - 1; // before the spacer
    if (column->indexOf(ui->performanceCard) < 0) {
        const bool first = m_size != Wide;
        for (QWidget *w : first ? QList<QWidget *>{ui->warningCard, ui->performanceCard, ui->geometryCard, ui->massCard, ui->exportNote}
                                : QList<QWidget *>{ui->performanceCard, ui->geometryCard, ui->massCard, ui->warningCard, ui->exportNote})
            column->insertWidget(at++, w);
    }
    if (phone && ui->centerColumn->indexOf(ui->exports) >= 0)
        ui->inputsColumn->insertWidget(ui->inputsColumn->indexOf(ui->exportNote), ui->exports);
    else if (!phone && ui->centerColumn->indexOf(ui->exports) < 0)
        ui->centerColumn->addWidget(ui->exports);
    // The nozzle: beside the inputs, or over them.
    ui->row->setDirection(phone ? QBoxLayout::BottomToTop : QBoxLayout::LeftToRight);
    ui->row->setStretch(0, phone ? 1 : 0);
    ui->row->setStretch(1, phone ? 0 : 1);
    ui->sidebar->setMinimumWidth(phone ? 0 : em(21));
    ui->sidebar->setMaximumWidth(phone ? QWIDGETSIZE_MAX : em(21));
    const int high = qMax(em(16), height() * 43 / 100);
    ui->center->setMinimumHeight(phone ? high : 0);
    ui->center->setMaximumHeight(phone ? high : QWIDGETSIZE_MAX);
    const int margin = phone ? 0 : em(1.2);
    ui->centerColumn->setContentsMargins(margin, phone ? em(0.6) : margin, margin, margin);
    ui->viewBox->setProperty("phone", phone);
    ui->viewBox->style()->polish(ui->viewBox);
    kit::place(ui->exportsGrid, {ui->saveStl, ui->saveStep, ui->saveCsv, ui->resetView}, width() > em(80) ? 4 : 2);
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
