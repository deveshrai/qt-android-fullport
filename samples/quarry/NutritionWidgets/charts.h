// The painted parts: the calorie ring, a bar toward a goal, the days' calories, the weight.
#pragma once

#include <QColor>
#include <QVariantList>
#include <QWidget>

class Ring : public QWidget // eaten against the goal, amber past it
{
    Q_OBJECT
public:
    explicit Ring(QWidget *parent = nullptr);
    void setValues(double value, double goal);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double m_value = 0, m_goal = 2000;
};

class GoalBar : public QWidget // "Protein 80 / 125 g" over its bar
{
    Q_OBJECT
public:
    GoalBar(const QString &name, const QColor &color, QWidget *parent = nullptr);
    void setValues(double value, double goal);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_name;
    QColor m_color;
    double m_value = 0, m_goal = 1;
};

class DayBars : public QWidget // calories a day, green within 10% of the goal
{
    Q_OBJECT
public:
    explicit DayBars(QWidget *parent = nullptr);
    void setDays(const QVariantList &rows, double goal);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVariantList m_rows;
    double m_goal = 2000;
};

class WeightLine : public QWidget // with the goal dashed
{
    Q_OBJECT
public:
    explicit WeightLine(QWidget *parent = nullptr);
    void setDays(const QVariantList &rows, double goal);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVariantList m_rows;
    double m_goal = 70;
};
