// The week's plan from the recipe book, with each day's total; fill the empty slots near the
// goal, or log today's plan.
#pragma once

#include "kit.h"

class Nutrition;
class QComboBox;

class PlanPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit PlanPage(Nutrition *nutrition, QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void refresh();
    struct Day
    {
        QLabel *kcal;
        QList<QComboBox *> meals;
    };
    Nutrition *m_nutrition;
    QStringList m_recipes;
    QLabel *m_note;
    QGridLayout *m_grid;
    QList<QWidget *> m_cards;
    QList<Day> m_days;
};
