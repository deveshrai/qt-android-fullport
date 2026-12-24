// Today: write a meal in your own words, check what it was understood as (and change it), see
// its Nutrition Facts, log it; the day's calories, macros and glycemic load; its meals.
#pragma once

#include "kit.h"

#include <QVariantMap>

class FactsLabel;
class GoalBar;
class Nutrition;
class QPlainTextEdit;
class QPushButton;
class Ring;

class TodayPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit TodayPage(Nutrition *nutrition, QWidget *parent = nullptr);
    void write(const QString &meal); // and understand it

private:
    void take(const QVariantMap &understood);
    void itemsChanged(); // totals, label
    void showItems();    // a row for each
    void refresh();      // the day
    void log();
    void arrange(int width);

    Nutrition *m_nutrition;
    QBoxLayout *m_halves, *m_dayRow;
    // The meal being written.
    QList<Chip *> m_types;
    QPlainTextEdit *m_words;
    QPushButton *m_understand, *m_ask, *m_log = nullptr;
    QLabel *m_note, *m_totals;
    QVBoxLayout *m_rows;
    QWidget *m_result;
    Card *m_factsCard;
    FactsLabel *m_facts;
    QVariantList m_items;
    QString m_recipe, m_source;
    int m_type = 0;
    // The day.
    Ring *m_ring;
    QList<GoalBar *> m_bars;
    QLabel *m_load;
    QVBoxLayout *m_meals;
};
