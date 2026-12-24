#include "historypage.h"

#include "charts.h"
#include "nutrition.h"

#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using kit::em;

HistoryPage::HistoryPage(Nutrition *nutrition, QWidget *parent)
    : ScrollPage(60, parent), m_nutrition(nutrition), m_bars(new DayBars), m_line(new WeightLine), m_grid(new QGridLayout)
{
    const kit::Colors &c = kit::colors();
    auto head = new QHBoxLayout;
    head->addWidget(kit::label(tr("History"), {}, 1.8, QFont::Bold), 1);
    auto span = new Segmented;
    span->setItems({tr("7 days"), tr("30 days")});
    span->setFixedWidth(em(11));
    connect(span, &Segmented::chosen, this, [this](int i) { m_days = i ? 30 : 7; refresh(); });
    head->addWidget(span);
    column()->addLayout(head);

    auto calories = new Card(tr("Calories"));
    m_note = kit::wrapped({}, c.muted, 0.9);
    calories->body()->addWidget(m_bars);
    calories->body()->addWidget(m_note);
    column()->addWidget(calories);

    m_grid->setSpacing(em());
    for (const QString &name : {tr("Average"), tr("Protein"), tr("Carbs"), tr("Fat"), tr("Days on target"), tr("Fiber"), tr("Glycemic load"), tr("Weight")}) {
        auto tile = new Card;
        auto figure = new ElideLabel({}, c.ink, 1.5, QFont::Bold);
        tile->body()->setSpacing(0);
        tile->body()->addWidget(new ElideLabel(name, c.muted, 0.95));
        tile->body()->addWidget(figure);
        m_tiles << tile;
        m_figures << figure;
    }
    column()->addLayout(m_grid);
    connect(this, &ScrollPage::widthChanged, this, [this](int width) { kit::place(m_grid, m_tiles, width >= em(38) ? 4 : 2); });

    auto weight = new Card(tr("Weight"));
    weight->body()->addWidget(m_line);
    auto row = new FlowLayout;
    m_weight = new QLineEdit;
    m_weight->setPlaceholderText(QStringLiteral("kg"));
    m_weight->setFixedWidth(em(5));
    m_weight->setInputMethodHints(Qt::ImhFormattedNumbersOnly);
    auto save = new QPushButton(tr("Save"));
    m_goal = kit::label({}, c.muted);
    QLabel *today = kit::label(tr("Today's weight"));
    today->setMinimumHeight(m_weight->sizeHint().height());
    m_goal->setMinimumHeight(m_weight->sizeHint().height());
    row->addWidget(today);
    row->addWidget(m_weight);
    row->addWidget(save);
    row->addWidget(m_goal);
    weight->body()->addLayout(row);
    column()->addWidget(weight);

    auto kilos = [this] { return m_weight->text().replace(QLatin1Char(','), QLatin1Char('.')).toDouble(); };
    save->setEnabled(false);
    connect(m_weight, &QLineEdit::textChanged, save, [save, kilos] { save->setEnabled(kilos() > 0); });
    connect(m_weight, &QLineEdit::returnPressed, save, &QPushButton::click);
    connect(save, &QPushButton::clicked, this, [this, kilos] {
        m_nutrition->setWeight(Nutrition::today(), kilos());
        m_weight->clear();
    });
    connect(nutrition, &Nutrition::changed, this, &HistoryPage::refresh);
    refresh();
}

void HistoryPage::refresh()
{
    const QVariantList rows = m_nutrition->history(m_days);
    const QVariantMap goals = m_nutrition->goals();
    const double goal = goals.value(QStringLiteral("kcal")).toDouble(), goalWeight = goals.value(QStringLiteral("weight")).toDouble();
    int logged = 0, onTarget = 0;
    double weight = 0;
    QVariantMap sums;
    for (const QVariant &v : rows) {
        const QVariantMap r = v.toMap();
        if (r.value(QStringLiteral("weight")).toDouble() > 0)
            weight = r.value(QStringLiteral("weight")).toDouble();
        if (!r.value(QStringLiteral("logged")).toBool())
            continue;
        ++logged;
        onTarget += qAbs(r.value(QStringLiteral("kcal")).toDouble() - goal) <= goal * 0.1;
        for (const char *key : {"kcal", "protein", "carbs", "fat", "fiber", "gl"})
            sums[QLatin1String(key)] = sums.value(QLatin1String(key)).toDouble() + r.value(QLatin1String(key)).toDouble();
    }
    auto average = [&](const char *key) { return QString::number(logged ? qRound(sums.value(QLatin1String(key)).toDouble() / logged) : 0); };
    m_bars->setDays(rows, goal);
    m_line->setDays(rows, goalWeight);
    m_note->setText(tr("Dashed: your goal, %1 kcal. Green: within 10% of it.").arg(qRound(goal)));
    m_goal->setText(tr("Goal %1 kg (dashed)").arg(goalWeight));
    const QStringList figures{tr("%1 kcal").arg(average("kcal")), tr("%1 g").arg(average("protein")), tr("%1 g").arg(average("carbs")), tr("%1 g").arg(average("fat")),
                              QStringLiteral("%1 / %2").arg(onTarget).arg(logged), tr("%1 g").arg(average("fiber")), average("gl"),
                              weight > 0 ? tr("%1 kg").arg(weight, 0, 'f', 1) : QStringLiteral("–")};
    for (int i = 0; i < figures.size(); ++i)
        m_figures.at(i)->setText(figures.at(i));
}
