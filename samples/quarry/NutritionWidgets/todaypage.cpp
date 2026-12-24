#include "todaypage.h"

#include "charts.h"
#include "factslabel.h"
#include "nutrition.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QCoreApplication>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTime>
#include <QToolButton>
#include <QVBoxLayout>

#include <functional>

using kit::em;

static QString whole(const QVariantMap &map, const char *key) { return QString::number(qRound(map.value(QLatin1String(key)).toDouble())); }
static QColor loadColor(int level) { return level == 2 ? QColor(0xdc, 0x26, 0x26) : level == 1 ? QColor(0xd9, 0x77, 0x06) : QColor(0x16, 0xa3, 0x4a); }

// An item of the meal, editable: name, amount, unit.
class ItemRow : public QWidget
{
public:
    ItemRow(Nutrition *nutrition, const QVariantMap &item, const std::function<void(const QVariantMap &)> &changed, const std::function<void()> &removed)
        : m_name(new QLineEdit), m_amount(new QLineEdit), m_unit(new QComboBox), m_kcal(kit::label())
    {
        auto row = new QHBoxLayout(this);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(em(0.3));
        m_name->setMinimumWidth(em(5));
        m_amount->setFixedWidth(em(3.2));
        m_amount->setAlignment(Qt::AlignRight);
        m_amount->setInputMethodHints(Qt::ImhFormattedNumbersOnly);
        m_unit->addItems(nutrition->units());
        m_unit->setMinimumWidth(em(4));
        m_kcal->setMinimumWidth(em(4));
        m_kcal->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        auto remove = new QToolButton;
        remove->setText(QStringLiteral("×"));
        remove->setToolTip(QCoreApplication::translate("TodayPage", "Remove"));
        row->addWidget(m_name, 1);
        row->addWidget(m_amount);
        row->addWidget(m_unit);
        row->addWidget(m_kcal);
        row->addWidget(remove);
        show(item);
        auto change = [this, changed](const QVariantMap &item) {
            show(item);
            changed(item);
        };
        connect(m_name, &QLineEdit::editingFinished, this, [=] {
            if (m_name->text() != m_item.value(QStringLiteral("name")).toString())
                change(nutrition->renamed(m_item, m_name->text()));
        });
        connect(m_amount, &QLineEdit::editingFinished, this, [=] {
            const double v = m_amount->text().replace(QLatin1Char(','), QLatin1Char('.')).toDouble();
            if (v > 0)
                change(nutrition->withAmount(m_item, v, m_item.value(QStringLiteral("unit")).toInt()));
        });
        connect(m_unit, &QComboBox::activated, this, [=](int unit) { change(nutrition->withAmount(m_item, m_item.value(QStringLiteral("amount")).toDouble(), unit)); });
        connect(remove, &QToolButton::clicked, this, removed);
    }

private:
    void show(const QVariantMap &item)
    {
        m_item = item;
        m_name->setText(item.value(QStringLiteral("name")).toString());
        m_name->setCursorPosition(0);
        m_amount->setText(QString::number(qRound(item.value(QStringLiteral("amount")).toDouble() * 100) / 100.0));
        m_unit->setCurrentIndex(item.value(QStringLiteral("unit")).toInt());
        m_kcal->setText(QCoreApplication::translate("TodayPage", "%1 kcal").arg(whole(item, "kcal")));
    }

    QVariantMap m_item;
    QLineEdit *m_name, *m_amount;
    QComboBox *m_unit;
    QLabel *m_kcal;
};

TodayPage::TodayPage(Nutrition *nutrition, QWidget *parent)
    : ScrollPage(0, parent), m_nutrition(nutrition)
{
    const kit::Colors &c = kit::colors();
    m_halves = new QHBoxLayout;
    m_halves->setSpacing(em());
    column()->addLayout(m_halves);
    auto left = new QVBoxLayout, right = new QVBoxLayout;
    left->setSpacing(em());
    right->setSpacing(em());
    m_halves->addLayout(left, 1);
    m_halves->addLayout(right, 1);

    // The meal being written.
    auto composer = new Card(tr("Log a meal"));
    left->addWidget(composer);
    auto types = new FlowLayout(em(0.3));
    auto group = new QButtonGroup(this);
    const QStringList names = nutrition->mealTypes();
    for (int i = 0; i < names.size(); ++i) {
        auto chip = new Chip(names.at(i), c.accent, true);
        types->addWidget(chip);
        group->addButton(chip, i);
        m_types << chip;
    }
    connect(group, &QButtonGroup::idToggled, this, [this](int id, bool on) {
        if (!on)
            return;
        m_type = id;
        if (m_log)
            m_log->setText(tr("Log %1").arg(m_nutrition->mealTypes().at(id).toLower()));
    });
    composer->body()->addLayout(types);
    m_words = new QPlainTextEdit;
    m_words->setPlaceholderText(tr("What did you eat? “two scrambled eggs, a slice of sourdough with butter and a flat white”"));
    m_words->setFixedHeight(em(4.8));
    m_words->setTabChangesFocus(true);
    composer->body()->addWidget(m_words);
    auto buttons = new QHBoxLayout;
    m_understand = new QPushButton(tr("Understand"));
    kit::setPrimary(m_understand);
    m_ask = new QPushButton(tr("Ask the AI"));
    buttons->addWidget(m_understand);
    buttons->addWidget(m_ask);
    buttons->addStretch();
    composer->body()->addLayout(buttons);
    m_note = kit::wrapped({}, c.muted);
    composer->body()->addWidget(m_note);
    m_rows = new QVBoxLayout;
    m_rows->setSpacing(em(0.3));
    composer->body()->addLayout(m_rows);
    m_result = new QWidget;
    auto result = new QHBoxLayout(m_result);
    result->setContentsMargins(0, 0, 0, 0);
    m_totals = kit::wrapped();
    m_totals->setFont(kit::font(1, QFont::Bold));
    m_log = new QPushButton;
    kit::setPrimary(m_log);
    result->addWidget(m_totals, 1);
    result->addWidget(m_log);
    composer->body()->addWidget(m_result);

    m_factsCard = new Card;
    m_facts = new FactsLabel;
    m_factsCard->body()->addWidget(m_facts);
    left->addWidget(m_factsCard);
    left->addStretch();

    // The day.
    auto day = new Card(tr("Today"));
    right->addWidget(day);
    m_dayRow = new QHBoxLayout;
    m_dayRow->setSpacing(em());
    m_ring = new Ring;
    m_dayRow->addWidget(m_ring, 0, Qt::AlignHCenter);
    auto bars = new QVBoxLayout;
    bars->setSpacing(em(0.5));
    for (const auto &[name, color] : {std::pair{tr("Protein"), QColor(0x0e, 0xa5, 0xe9)}, {tr("Carbs"), QColor(0xf5, 0x9e, 0x0b)},
                                      {tr("Fat"), QColor(0xa8, 0x55, 0xf7)}, {tr("Fiber"), QColor(0x16, 0xa3, 0x4a)}}) {
        m_bars << new GoalBar(name, color);
        bars->addWidget(m_bars.last());
    }
    m_dayRow->addLayout(bars, 1);
    day->body()->addLayout(m_dayRow);
    m_load = kit::wrapped();
    day->body()->addWidget(m_load);
    m_meals = new QVBoxLayout;
    m_meals->setSpacing(em());
    right->addLayout(m_meals);
    right->addStretch();

    const int hour = QTime::currentTime().hour();
    m_types.at(hour < 11 ? 0 : hour < 15 ? 1 : hour < 21 ? 2 : 3)->setChecked(true);
    auto canUnderstand = [this] {
        const bool any = !m_words->toPlainText().trimmed().isEmpty();
        m_understand->setEnabled(any);
        m_ask->setEnabled(any && !m_nutrition->aiBusy());
        m_ask->setText(m_nutrition->aiBusy() ? tr("Asking…") : tr("Ask the AI"));
    };
    canUnderstand();
    connect(m_words, &QPlainTextEdit::textChanged, this, canUnderstand);
    connect(nutrition, &Nutrition::aiBusyChanged, this, canUnderstand);
    connect(m_understand, &QPushButton::clicked, this, [this] { take(m_nutrition->understand(m_words->toPlainText())); });
    connect(m_ask, &QPushButton::clicked, this, [this] { m_nutrition->understandWithAi(m_words->toPlainText()); });
    connect(nutrition, &Nutrition::understood, this, &TodayPage::take);
    connect(nutrition, &Nutrition::aiFailed, this, [this](const QString &message) { m_note->setText(message); m_note->show(); });
    connect(m_log, &QPushButton::clicked, this, &TodayPage::log);
    connect(nutrition, &Nutrition::changed, this, &TodayPage::refresh);
    connect(this, &ScrollPage::widthChanged, this, &TodayPage::arrange);
    m_note->hide();
    showItems();
    refresh();
}

void TodayPage::arrange(int width)
{
    const bool two = width >= em(58);
    m_halves->setDirection(two ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    const int card = (two ? (width - em()) / 2 : width) - em(2);
    m_dayRow->setDirection(card >= em(20) ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
}

void TodayPage::write(const QString &meal)
{
    m_words->setPlainText(meal);
    take(m_nutrition->understand(meal));
}

void TodayPage::take(const QVariantMap &u)
{
    m_items = u.value(QStringLiteral("items")).toList();
    m_recipe = u.value(QStringLiteral("recipe")).toString();
    m_source = u.value(QStringLiteral("source")).toString();
    const QString unknown = u.value(QStringLiteral("unknown")).toStringList().join(QStringLiteral(", "));
    QString note = tr("Understood by %1").arg(m_source);
    if (!m_recipe.isEmpty())
        note += tr(" · recognized as %1").arg(m_recipe);
    if (!unknown.isEmpty())
        note += tr(" · didn't understand: %1").arg(unknown);
    m_note->setText(note);
    m_note->show();
    showItems();
}

void TodayPage::showItems()
{
    kit::clear(m_rows);
    for (int i = 0; i < m_items.size(); ++i)
        m_rows->addWidget(new ItemRow(m_nutrition, m_items.at(i).toMap(),
                                      [this, i](const QVariantMap &item) { m_items[i] = item; itemsChanged(); },
                                      [this, i] { m_items.removeAt(i); showItems(); }));
    itemsChanged();
}

void TodayPage::itemsChanged()
{
    const QVariantMap t = m_nutrition->totals(m_items);
    m_result->setVisible(!m_items.isEmpty());
    m_factsCard->setVisible(!m_items.isEmpty());
    m_totals->setText(tr("%1 kcal · P %2 g · C %3 g · F %4 g · GL %5").arg(whole(t, "kcal"), whole(t, "protein"), whole(t, "carbs"), whole(t, "fat"), whole(t, "gl")));
    m_facts->setFacts(t, m_nutrition->label(t));
}

void TodayPage::log()
{
    m_nutrition->logMeal(m_nutrition->mealTypes().at(m_type), m_words->toPlainText(), m_items, m_recipe, m_source);
    m_words->clear();
    m_items.clear();
    m_recipe.clear();
    m_note->hide();
    showItems();
}

void TodayPage::refresh()
{
    const kit::Colors &c = kit::colors();
    const QString today = Nutrition::today();
    const QVariantMap t = m_nutrition->dayTotals(today), g = m_nutrition->goals();
    const double kcal = g.value(QStringLiteral("kcal")).toDouble();
    auto grams = [&](const char *key, double perGram) { return kcal * g.value(QLatin1String(key)).toDouble() / 100 / perGram; };
    m_ring->setValues(t.value(QStringLiteral("kcal")).toDouble(), kcal);
    m_bars.at(0)->setValues(t.value(QStringLiteral("protein")).toDouble(), grams("protein", 4));
    m_bars.at(1)->setValues(t.value(QStringLiteral("carbs")).toDouble(), grams("carbs", 4));
    m_bars.at(2)->setValues(t.value(QStringLiteral("fat")).toDouble(), grams("fat", 9));
    m_bars.at(3)->setValues(t.value(QStringLiteral("fiber")).toDouble(), g.value(QStringLiteral("fiber")).toDouble());
    const double gl = t.value(QStringLiteral("gl")).toDouble(), gi = t.value(QStringLiteral("gi")).toDouble();
    const int level = m_nutrition->dayLevel(gl);
    m_load->setText(tr("Glycemic load <b><font color='%1'>%2</font></b> (%3)").arg(loadColor(level).name()).arg(qRound(gl))
                        .arg(level == 2 ? tr("high") : level == 1 ? tr("medium") : tr("low"))
                    + (gi >= 0 ? tr(" · average GI %1").arg(qRound(gi)) : QString()));

    kit::clear(m_meals);
    const QVariantList meals = m_nutrition->meals(today);
    if (meals.isEmpty())
        m_meals->addWidget(kit::label(tr("Nothing logged yet today."), c.muted));
    for (int i = 0; i < meals.size(); ++i) {
        const QVariantMap meal = meals.at(i).toMap(), totals = meal.value(QStringLiteral("totals")).toMap();
        auto card = new Card;
        card->body()->setSpacing(em(0.3));
        auto head = new QHBoxLayout;
        head->setSpacing(em(0.5));
        head->addWidget(kit::label(QStringLiteral("<b>%1</b>  %2").arg(meal.value(QStringLiteral("type")).toString(), meal.value(QStringLiteral("time")).toString())), 1);
        const double load = totals.value(QStringLiteral("gl")).toDouble();
        head->addWidget(new Chip(QStringLiteral("GL %1").arg(qRound(load)), loadColor(m_nutrition->mealLevel(load)), false));
        head->addWidget(kit::label(tr("%1 kcal").arg(whole(totals, "kcal")), {}, 1, QFont::Bold));
        auto remove = new QToolButton;
        remove->setText(QStringLiteral("×"));
        remove->setToolTip(tr("Remove the meal"));
        connect(remove, &QToolButton::clicked, this, [this, today, i] { m_nutrition->removeMeal(today, i); });
        head->addWidget(remove);
        card->body()->addLayout(head);
        const QString recipe = meal.value(QStringLiteral("recipe")).toString(), words = recipe.isEmpty() ? meal.value(QStringLiteral("text")).toString() : recipe;
        if (!words.isEmpty())
            card->body()->addWidget(kit::wrapped(words, c.muted));
        for (const QVariant &v : meal.value(QStringLiteral("items")).toList()) {
            const QVariantMap item = v.toMap();
            auto line = new QHBoxLayout;
            line->setSpacing(em(0.4));
            line->addWidget(new ElideLabel(item.value(QStringLiteral("name")).toString(), c.ink), 1);
            auto figure = [&](const QString &text, const QColor &ink, double width) {
                QLabel *l = kit::label(text, ink);
                l->setAlignment(Qt::AlignRight);
                l->setMinimumWidth(em(width));
                line->addWidget(l);
            };
            figure(tr("%1 g").arg(whole(item, "grams")), c.muted, 3);
            figure(QStringLiteral("GL %1").arg(whole(item, "gl")), c.muted, 3);
            figure(whole(item, "kcal"), c.ink, 2.4);
            card->body()->addLayout(line);
        }
        m_meals->addWidget(card);
    }
}
