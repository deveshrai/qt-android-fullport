#include "goalspage.h"

#include "nutrition.h"

#include <QPushButton>

using kit::em;

GoalsPage::GoalsPage(Nutrition *nutrition, QWidget *parent)
    : ScrollPage(40, parent), m_nutrition(nutrition)
{
    column()->addWidget(kit::label(tr("Goals"), {}, 1.8, QFont::Bold));
    auto inCard = [this](const QString &title, auto &form) {
        auto card = new Card(title);
        auto w = new QWidget;
        form.setupUi(w);
        form.column->setContentsMargins(0, 0, 0, 0);
        form.column->setSpacing(em(0.6));
        form.fields->setHorizontalSpacing(em());
        form.fields->setVerticalSpacing(em(0.4));
        card->body()->addWidget(w);
        column()->addWidget(card);
    };
    inCard(tr("Each day"), m_goals);
    inCard(tr("AI"), m_ai);
    kit::setInk(m_ai.help, kit::colors().muted);
    for (QLabel *unit : {m_goals.kcalUnit, m_goals.proteinUnit, m_goals.carbsUnit, m_goals.fatUnit, m_goals.fiberUnit, m_goals.weightUnit})
        unit->setMinimumWidth(em(2.2));
    auto reset = new QPushButton(tr("Start again with the sample data"));
    column()->addWidget(reset, 0, Qt::AlignLeft);
    connect(reset, &QPushButton::clicked, nutrition, &Nutrition::resetData);

    m_fields = {{"kcal", m_goals.kcal}, {"protein", m_goals.protein}, {"carbs", m_goals.carbs}, {"fat", m_goals.fat}, {"fiber", m_goals.fiber}, {"weight", m_goals.weight}};
    for (const auto &[key, field] : std::as_const(m_fields))
        connect(field, &QLineEdit::editingFinished, this, [this, key = key, field = field] {
            bool ok = false;
            const double v = field->text().replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&ok);
            if (ok && v >= 0)
                m_nutrition->setGoal(QLatin1String(key), v);
            else
                refresh();
        });
    connect(m_ai.url, &QLineEdit::editingFinished, this, [this] { m_nutrition->setGoal(QStringLiteral("aiUrl"), m_ai.url->text().trimmed()); });
    connect(m_ai.model, &QLineEdit::editingFinished, this, [this] { m_nutrition->setGoal(QStringLiteral("aiModel"), m_ai.model->text().trimmed()); });
    auto say = [this](const QString &text, bool ok) {
        m_ai.result->setText(text);
        kit::setInk(m_ai.result, ok ? QColor(0x15, 0x80, 0x3d) : QColor(0xb4, 0x53, 0x09));
        m_ai.result->setVisible(!text.isEmpty());
    };
    say({}, true);
    connect(m_ai.test, &QPushButton::clicked, this, [this, say] {
        say(tr("Trying…"), true);
        m_nutrition->testAi(m_ai.url->text(), m_ai.model->text());
    });
    connect(nutrition, &Nutrition::aiTested, this, [say](bool ok, const QString &message) { say(message, ok); });
    connect(nutrition, &Nutrition::changed, this, &GoalsPage::refresh);
    refresh();
}

void GoalsPage::refresh()
{
    const QVariantMap g = m_nutrition->goals();
    auto number = [&g](const char *key) { return g.value(QLatin1String(key)).toDouble(); };
    for (const auto &[key, field] : std::as_const(m_fields))
        field->setText(QString::number(number(key)));
    m_ai.url->setText(g.value(QStringLiteral("aiUrl")).toString());
    m_ai.model->setText(g.value(QStringLiteral("aiModel")).toString());
    const double sum = number("protein") + number("carbs") + number("fat"), kcal = number("kcal");
    m_goals.split->setText(sum == 100 ? tr("That's %1 g protein, %2 g carbs and %3 g fat.").arg(qRound(kcal * number("protein") / 400))
                                            .arg(qRound(kcal * number("carbs") / 400)).arg(qRound(kcal * number("fat") / 900))
                                      : tr("The split adds up to %1%, not 100%.").arg(sum));
    kit::setInk(m_goals.split, sum == 100 ? kit::colors().muted : QColor(0xb4, 0x53, 0x09));
}
