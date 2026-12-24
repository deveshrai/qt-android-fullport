// The painted parts: a line through values, the next hours, the week's ranges, the years.
#pragma once

#include "kit.h"
#include "wx.h"

// A translucent card with a small title.
class GlassCard : public Card
{
    Q_OBJECT
public:
    explicit GlassCard(const QString &title, QWidget *parent = nullptr);
};

class Sparkline : public QWidget // a line, and an optional second one, on a shared scale
{
    Q_OBJECT
public:
    explicit Sparkline(int heightEm, QWidget *parent = nullptr);
    void setValues(const QList<double> &values, const QList<double> &second = {});

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<double> m_values, m_second;
};

class HoursView : public QWidget // hour by hour: time, sky, temperature, chance of rain
{
    Q_OBJECT
public:
    explicit HoursView(QWidget *parent = nullptr);
    void setHours(const QList<Wx::Hour> &hours);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<Wx::Hour> m_hours;
};

struct Range // a bar from low to high
{
    QString name, note;
    double lo, hi;
    QString icon;
    bool marked = false;
};

class WeekView : public QWidget // each day's range on the week's scale, with now on today's
{
    Q_OBJECT
public:
    explicit WeekView(QWidget *parent = nullptr);
    void setDays(const QList<Range> &days, double now);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<Range> m_days;
    double m_now = 0;
};

class YearsView : public QWidget // the same date in other years
{
    Q_OBJECT
public:
    explicit YearsView(QWidget *parent = nullptr);
    void setYears(const QList<Range> &years);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<Range> m_years;
};
