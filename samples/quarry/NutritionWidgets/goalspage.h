// Goals, the macro split, goal weight (goals.ui), and the AI's server and model with a
// connection test (ai.ui).
#pragma once

#include "kit.h"
#include "ui_ai.h"
#include "ui_goals.h"

class Nutrition;

class GoalsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit GoalsPage(Nutrition *nutrition, QWidget *parent = nullptr);

private:
    void refresh();
    Nutrition *m_nutrition;
    Ui::GoalsForm m_goals;
    Ui::AiForm m_ai;
    QList<std::pair<const char *, QLineEdit *>> m_fields;
};
