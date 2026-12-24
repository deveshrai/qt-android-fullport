#include "planpage.h"

#include "nutrition.h"

#include <QComboBox>
#include <QEvent>
#include <QGridLayout>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

using kit::em;

PlanPage::PlanPage(Nutrition *nutrition, QWidget *parent)
    : ScrollPage(0, parent), m_nutrition(nutrition), m_note(kit::wrapped({}, QColor(0x15, 0x80, 0x3d))), m_grid(new QGridLayout)
{
    m_recipes << QStringLiteral("—");
    for (const QVariant &r : nutrition->recipes())
        m_recipes << r.toMap().value(QStringLiteral("name")).toString();

    column()->addWidget(kit::label(tr("Meal plan"), {}, 1.8, QFont::Bold));
    auto buttons = new FlowLayout;
    auto fill = new QPushButton(tr("Fill the empty slots")), log = new QPushButton(tr("Log today's plan"));
    kit::setPrimary(log);
    buttons->addWidget(fill);
    buttons->addWidget(log);
    column()->addLayout(buttons);
    m_note->hide();
    column()->addWidget(m_note);

    m_grid->setSpacing(em());
    const int today = QDate::currentDate().dayOfWeek() - 1;
    for (int d = 0; d < 7; ++d) {
        auto card = new Card;
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        if (d == today)
            card->setFill(kit::colors().base, kit::colors().accent, 2);
        const QString name = QLocale().standaloneDayName(d + 1);
        auto head = new QHBoxLayout;
        Day day{kit::label(), {}};
        head->addWidget(new ElideLabel(d == today ? tr("%1 · today").arg(name) : name, {}, 1, QFont::Bold), 1);
        head->addWidget(day.kcal);
        card->body()->addLayout(head);
        card->body()->setSpacing(em(0.15));
        for (const QString &type : nutrition->mealTypes()) {
            auto box = new QComboBox;
            box->addItems(m_recipes);
            box->setMinimumContentsLength(6);
            box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            box->setFocusPolicy(Qt::StrongFocus);
            box->installEventFilter(this);
            connect(box, &QComboBox::activated, this, [this, d, type](int i) { m_nutrition->plan(d, type, i > 0 ? m_recipes.at(i) : QString()); });
            QLabel *l = kit::label(type, kit::colors().muted, 0.9);
            l->setContentsMargins(0, em(0.25), 0, 0);
            card->body()->addWidget(l);
            card->body()->addWidget(box);
            day.meals << box;
        }
        m_cards << card;
        m_days << day;
    }
    column()->addLayout(m_grid);
    connect(this, &ScrollPage::widthChanged, this, [this](int width) { kit::place(m_grid, m_cards, width >= em(68) ? 4 : width >= em(34) ? 2 : 1); });
    connect(fill, &QPushButton::clicked, nutrition, &Nutrition::fillPlan);
    connect(log, &QPushButton::clicked, this, [this] {
        const int n = m_nutrition->logTodaysPlan();
        m_note->setText(n == 0 ? tr("Nothing planned for today.") : n == 1 ? tr("Logged 1 meal for today.") : tr("Logged %1 meals for today.").arg(n));
        m_note->show();
    });
    connect(nutrition, &Nutrition::changed, this, &PlanPage::refresh);
    refresh();
}

void PlanPage::refresh()
{
    const double goal = m_nutrition->goals().value(QStringLiteral("kcal")).toDouble();
    const QStringList types = m_nutrition->mealTypes();
    for (int d = 0; d < m_days.size(); ++d) {
        const double kcal = m_nutrition->plannedKcal(d);
        m_days.at(d).kcal->setText(tr("%1 kcal").arg(qRound(kcal)));
        kit::setInk(m_days.at(d).kcal, qAbs(kcal - goal) <= goal * 0.1 ? QColor(0x15, 0x80, 0x3d) : kit::colors().muted);
        for (int t = 0; t < types.size(); ++t)
            m_days.at(d).meals.at(t)->setCurrentIndex(qMax(0, int(m_recipes.indexOf(m_nutrition->planned(d, types.at(t))))));
    }
}

// The wheel scrolls the page, rather than change the meal it happens to pass over.
bool PlanPage::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Wheel) {
        event->ignore();
        return true;
    }
    return ScrollPage::eventFilter(watched, event);
}
