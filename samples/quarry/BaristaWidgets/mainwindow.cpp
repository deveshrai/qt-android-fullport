#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "drinktile.h"
#include "kit.h"

#include <QTimer>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_timer(new QTimer(this))
{
    ui->setupUi(this);
    // What a form can't say: sizes that follow the font.
    ui->row->setContentsMargins(em(), em(), 0, em());
    ui->row->setSpacing(0);
    ui->row->setStretch(0, 2);
    ui->row->setStretch(1, 3);
    ui->panelColumn->setContentsMargins(em(), em(0.4), em(), em(0.8));
    ui->panelColumn->setSpacing(em(0.8));
    ui->menuTitle->setFont(kit::font(1.3, QFont::Bold));
    ui->menu->setSpacing(em(0.6));
    ui->grid->setHorizontalSpacing(em());
    ui->grid->setVerticalSpacing(em(0.6));
    ui->grid->setContentsMargins(em(), em(0.9), em(), em(0.9));
    ui->options->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    ui->words->setSpacing(0);
    kit::setInk(ui->summary, kit::colors().muted);
    ui->price->setFont(kit::font(1.7, QFont::Bold));
    ui->brew->setFont(kit::font(1, QFont::Bold));
    ui->brew->setMinimumSize(em(8), em(2.6));
    ui->order->setStretch(0, 1);
    kit::fingerScroll(ui->panel);
    kit::letShrink(this);

    // The menu.
    for (int i = 0; i < Coffee::menu().size(); ++i) {
        auto tile = new DrinkTile(Coffee::menu().at(i));
        tile->setChecked(i == m_drink);
        connect(tile, &DrinkTile::clicked, this, [this, i] { m_drink = i; optionsChanged(); });
        m_tiles << tile;
    }
    ui->panel->viewport()->installEventFilter(this);
    placeMenu();

    // The options.
    ui->size->setItems(Coffee::sizes());
    ui->milk->setItems(Coffee::milks());
    ui->sugar->setItems({QStringLiteral("0"), QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3")});
    ui->size->setCurrent(m_options.size);
    ui->strengthText->setMinimumWidth(em(5));
    ui->strength->setMinimumHeight(em(1.6)); // easy to hit with a finger
    ui->temperature->setMinimumHeight(em(1.6));
    connect(ui->size, &Segmented::chosen, this, [this](int i) { m_options.size = i; optionsChanged(); });
    connect(ui->milk, &Segmented::chosen, this, [this](int i) { m_options.milk = i; optionsChanged(); });
    connect(ui->sugar, &Segmented::chosen, this, [this](int i) { m_options.sugar = i; optionsChanged(); });
    connect(ui->strength, &QSlider::valueChanged, this, [this](int v) { m_options.strength = v; optionsChanged(); });
    connect(ui->temperature, &QSlider::valueChanged, this, [this](int v) { m_options.temperature = v; optionsChanged(); });
    connect(ui->extraShot, &Switch::toggled, this, [this](bool on) { m_options.extraShot = on; optionsChanged(); });

    connect(ui->brew, &QPushButton::clicked, this, &MainWindow::brew);
    connect(ui->machine, &Machine::refill, this, [this] { m_water = m_beans = 1; m_note.clear(); showMachine(); });
    m_timer->setInterval(33);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::tick);
    optionsChanged();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::pickDrink(const QString &name)
{
    for (int i = 0; i < Coffee::menu().size(); ++i)
        if (Coffee::menu().at(i).name.compare(name, Qt::CaseInsensitive) == 0)
            m_tiles.at(i)->click();
}

void MainWindow::pickSize(const QString &name)
{
    const int i = int(Coffee::sizes().indexOf(name, 0, Qt::CaseInsensitive));
    if (i < 0)
        return;
    m_options.size = i;
    ui->size->setCurrent(i);
    optionsChanged();
}

void MainWindow::optionsChanged()
{
    for (DrinkTile *tile : std::as_const(m_tiles))
        tile->setOptions(m_options);
    const bool milk = Coffee::hasMilk(drink());
    ui->milk->setEnabled(milk);
    ui->milkLabel->setEnabled(milk);
    ui->strengthText->setText(Coffee::strengths().at(m_options.strength - 1));
    ui->temperatureText->setText(QStringLiteral("%1°C").arg(m_options.temperature));
    ui->summary->setText(Coffee::summary(drink(), m_options));
    ui->price->setText(Coffee::money(Coffee::price(drink(), m_options)));
    showMachine();
}

void MainWindow::brew()
{
    if (busy())
        return;
    const double scale = Coffee::sizeFactor(m_options.size);
    if (m_water < 0.12 * scale || m_beans < 0.06 * m_options.strength / 3) {
        m_stage = Idle;
        m_note = tr("Refill me");
        showMachine();
        return;
    }
    m_recipe = Coffee::recipe(drink(), m_options);
    m_brewOptions = m_options;
    m_water -= 0.12 * scale;
    m_beans = qMax(0.0, m_beans - 0.06 * m_options.strength / 3 - (m_options.extraShot ? 0.04 : 0));
    m_elapsed = m_progress = m_steam = 0;
    m_stage = Grinding;
    m_clock.start();
    m_timer->start();
    showMachine();
}

void MainWindow::tick()
{
    // The time that passed, not the timer's: a slow screen drops pictures, not seconds.
    const double dt = qMin(0.25, m_clock.restart() / 1000.0);
    m_phase += dt * 3.6;
    switch (m_stage) {
    case Grinding:
        m_elapsed += dt;
        if (m_elapsed >= 1.5)
            m_stage = Pouring;
        break;
    case Pouring:
        m_elapsed += dt;
        m_progress = qMin(1.0, m_progress + dt / 7);
        if (m_progress >= 1) {
            m_stage = Done;
            m_steam = 1;
        }
        break;
    case Done:
        m_steam = qMax(0.0, m_steam - dt / 25); // it cools
        if (m_steam <= 0.01)
            m_timer->stop();
        break;
    case Idle:
        m_timer->stop();
        break;
    }
    showMachine();
}

void MainWindow::showMachine()
{
    const Liquid now = m_stage == Pouring ? Coffee::pouring(m_recipe, m_progress) : Liquid::None;
    Machine::State s;
    switch (m_stage) {
    case Idle: s.status = m_note.isEmpty() ? tr("Ready") : m_note; break;
    case Grinding: s.status = tr("Grinding the beans"); s.progress = m_elapsed / 1.5 * 0.15; break;
    case Pouring: s.status = Coffee::stepName(now); s.progress = 0.15 + m_progress * 0.85; break;
    case Done: s.status = m_steam > 0.05 ? tr("Enjoy!") : tr("Cooled down"); s.progress = 1; break;
    }
    s.detail = Coffee::summary(drink(), m_stage == Idle ? m_options : m_brewOptions);
    s.elapsed = m_elapsed;
    s.busy = busy();
    if (now != Liquid::None)
        s.stream = Coffee::color(now, m_brewOptions);
    if (m_stage == Pouring || m_stage == Done)
        s.cup.layers = Coffee::layersAt(m_recipe, m_progress, m_brewOptions);
    s.cup.steam = m_steam;
    s.cup.phase = m_phase;
    s.water = m_water;
    s.beans = m_beans;
    ui->machine->setState(s);

    if (ui->brew->isEnabled() == busy()) { // the order can't change while it brews
        ui->brew->setEnabled(!busy());
        ui->brew->setText(busy() ? tr("Brewing…") : tr("Brew"));
        ui->options->setEnabled(!busy());
        for (DrinkTile *tile : std::as_const(m_tiles))
            tile->setEnabled(!busy());
    }
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    const bool wide = width() >= em(40);
    if (wide != m_wide) {
        m_wide = wide;
        // The machine beside the panel, or on top of it.
        if (wide) {
            ui->machine->setFixedHeight(QWIDGETSIZE_MAX);
            ui->machine->setMinimumHeight(0);
            ui->row->insertWidget(0, ui->machine, 2);
        } else {
            ui->panelColumn->insertWidget(0, ui->machine);
            ui->machine->setFixedHeight(em(24));
        }
        ui->row->setContentsMargins(wide ? em() : 0, wide ? em() : 0, 0, wide ? em() : 0);
    }
    QMainWindow::resizeEvent(event);
}

// The panel's own width decides: it comes after the window's.
bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize)
        placeMenu();
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::placeMenu()
{
    const QMargins m = ui->panelColumn->contentsMargins();
    const int width = ui->panel->viewport()->width() - m.left() - m.right();
    const QList<QWidget *> tiles(m_tiles.begin(), m_tiles.end());
    if (const int columns = qBound(2, int(width / em(8.5)), 8); columns != m_columns) {
        m_columns = columns;
        kit::place(ui->menu, tiles, columns);
    }
}
