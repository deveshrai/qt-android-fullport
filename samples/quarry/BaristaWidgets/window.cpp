#include "window.h"

#include "drinktile.h"
#include "kit.h"
#include "machine.h"

#include <QHBoxLayout>
#include <QPushButton>
#include <QTimer>

using kit::em;

Window::Window(QWidget *parent)
    : QWidget(parent), m_machine(new Machine), m_panel(new ScrollPage), m_row(new QHBoxLayout(this)), m_timer(new QTimer(this))
{
    setWindowTitle(tr("Barista"));
    resize(1200, 800);
    m_row->setContentsMargins(em(), em(), 0, em());
    m_row->setSpacing(0);
    m_row->addWidget(m_machine, 2);
    m_row->addWidget(m_panel, 3);
    kit::letShrink(this);
    QVBoxLayout *col = m_panel->column();

    // The menu.
    col->addWidget(kit::label(tr("Menu"), {}, 1.3, QFont::Bold));
    m_menu = new QGridLayout;
    m_menu->setSpacing(em(0.6));
    for (int i = 0; i < Coffee::menu().size(); ++i) {
        auto tile = new DrinkTile(Coffee::menu().at(i));
        tile->setChecked(i == m_drink);
        connect(tile, &DrinkTile::clicked, this, [this, i] { m_drink = i; optionsChanged(); });
        m_tiles << tile;
    }
    col->addLayout(m_menu);
    connect(m_panel, &ScrollPage::widthChanged, this, [this](int width) {
        QList<QWidget *> tiles(m_tiles.begin(), m_tiles.end());
        kit::place(m_menu, tiles, qBound(2, int(width / em(8.5)), 8));
    });

    // The options: options.ui, in a white card.
    auto card = new Card;
    m_optionsBox = new QWidget;
    m_form.setupUi(m_optionsBox);
    m_form.grid->setContentsMargins(0, 0, 0, 0);
    m_form.grid->setHorizontalSpacing(em());
    m_form.grid->setVerticalSpacing(em(0.6));
    m_form.size->setItems(Coffee::sizes());
    m_form.milk->setItems(Coffee::milks());
    m_form.sugar->setItems({QStringLiteral("0"), QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3")});
    m_form.size->setCurrent(m_options.size);
    m_form.strengthText->setMinimumWidth(em(5));
    m_form.strength->setMinimumHeight(em(1.6)); // easy to hit with a finger
    m_form.temperature->setMinimumHeight(em(1.6));
    connect(m_form.size, &Segmented::chosen, this, [this](int i) { m_options.size = i; optionsChanged(); });
    connect(m_form.milk, &Segmented::chosen, this, [this](int i) { m_options.milk = i; optionsChanged(); });
    connect(m_form.sugar, &Segmented::chosen, this, [this](int i) { m_options.sugar = i; optionsChanged(); });
    connect(m_form.strength, &QSlider::valueChanged, this, [this](int v) { m_options.strength = v; optionsChanged(); });
    connect(m_form.temperature, &QSlider::valueChanged, this, [this](int v) { m_options.temperature = v; optionsChanged(); });
    connect(m_form.extraShot, &Switch::toggled, this, [this](bool on) { m_options.extraShot = on; optionsChanged(); });
    card->body()->addWidget(m_optionsBox);
    col->addWidget(card);

    // What it comes to, and Brew.
    auto order = new QHBoxLayout;
    auto words = new QVBoxLayout;
    words->setSpacing(0);
    m_summary = kit::wrapped({}, QColor(0x8a, 0x7b, 0x6f));
    m_price = kit::label({}, {}, 1.7, QFont::Bold);
    words->addWidget(m_summary);
    words->addWidget(m_price);
    order->addLayout(words, 1);
    m_brew = new QPushButton(tr("Brew"));
    kit::setPrimary(m_brew);
    m_brew->setFont(kit::font(1, QFont::Bold));
    m_brew->setMinimumSize(em(8), em(2.6));
    order->addWidget(m_brew);
    col->addLayout(order);
    connect(m_brew, &QPushButton::clicked, this, &Window::brew);

    connect(m_machine, &Machine::refill, this, [this] { m_water = m_beans = 1; m_note.clear(); showMachine(); });
    m_timer->setInterval(33);
    connect(m_timer, &QTimer::timeout, this, &Window::tick);
    optionsChanged();
}

void Window::pickDrink(const QString &name)
{
    for (int i = 0; i < Coffee::menu().size(); ++i)
        if (Coffee::menu().at(i).name.compare(name, Qt::CaseInsensitive) == 0)
            m_tiles.at(i)->click();
}

void Window::pickSize(const QString &name)
{
    const int i = int(Coffee::sizes().indexOf(name, 0, Qt::CaseInsensitive));
    if (i < 0)
        return;
    m_options.size = i;
    m_form.size->setCurrent(i);
    optionsChanged();
}

void Window::optionsChanged()
{
    for (DrinkTile *tile : std::as_const(m_tiles))
        tile->setOptions(m_options);
    const bool milk = Coffee::hasMilk(drink());
    m_form.milk->setEnabled(milk);
    m_form.milkLabel->setEnabled(milk);
    m_form.strengthText->setText(Coffee::strengths().at(m_options.strength - 1));
    m_form.temperatureText->setText(QStringLiteral("%1°C").arg(m_options.temperature));
    m_summary->setText(Coffee::summary(drink(), m_options));
    m_price->setText(Coffee::money(Coffee::price(drink(), m_options)));
    showMachine();
}

void Window::brew()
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

void Window::tick()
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

void Window::showMachine()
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
    m_machine->setState(s);

    if (m_brew->isEnabled() == busy()) { // the order can't change while it brews
        m_brew->setEnabled(!busy());
        m_brew->setText(busy() ? tr("Brewing…") : tr("Brew"));
        m_optionsBox->setEnabled(!busy());
        for (DrinkTile *tile : std::as_const(m_tiles))
            tile->setEnabled(!busy());
    }
}

void Window::resizeEvent(QResizeEvent *event)
{
    const bool wide = width() >= em(40);
    if (wide != m_wide) {
        m_wide = wide;
        if (wide) {
            m_machine->setFixedHeight(QWIDGETSIZE_MAX);
            m_machine->setMinimumHeight(0);
            m_row->insertWidget(0, m_machine, 2);
        } else {
            m_panel->column()->insertWidget(0, m_machine);
            m_machine->setFixedHeight(em(24));
        }
        m_row->setContentsMargins(wide ? em() : 0, wide ? em() : 0, 0, wide ? em() : 0);
    }
    QWidget::resizeEvent(event);
}
