// History: calories for 7 or 30 days against the goal, average macros, days on target, weight.
#pragma once

#include "kit.h"

class DayBars;
class Nutrition;
class QLineEdit;
class WeightLine;

class HistoryPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit HistoryPage(Nutrition *nutrition, QWidget *parent = nullptr);

private:
    void refresh();
    Nutrition *m_nutrition;
    int m_days = 7;
    DayBars *m_bars;
    WeightLine *m_line;
    QLabel *m_note, *m_goal;
    QLineEdit *m_weight;
    QGridLayout *m_grid;
    QList<QWidget *> m_tiles;
    QList<QLabel *> m_figures;
};
