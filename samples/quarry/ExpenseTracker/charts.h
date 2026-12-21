// The dashboard's charts, painted with QPainter (used in the .ui files as promoted widgets).
#pragma once

#include <QColor>
#include <QList>
#include <QString>
#include <QWidget>

// Spending by category as a ring, with the month's total in the middle.
class DonutChart : public QWidget
{
    Q_OBJECT
public:
    struct Slice
    {
        QColor color;
        qint64 value = 0;
        QString label;
    };

    explicit DonutChart(QWidget *parent = nullptr);
    void setSlices(const QList<Slice> &slices, const QString &centerText);
    QSize sizeHint() const override { return {240, 240}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QList<Slice> m_slices;
    QString m_center;
};

// Income and spending side by side for each of the last months.
class FlowChart : public QWidget
{
    Q_OBJECT
public:
    struct Month
    {
        QString label;
        qint64 income = 0;
        qint64 spending = 0;
    };

    explicit FlowChart(QWidget *parent = nullptr);
    void setMonths(const QList<Month> &months);
    QSize sizeHint() const override { return {420, 240}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QList<Month> m_months;
};
