// Small parts used on several pages.
#pragma once
#include <QFrame>
#include <QLabel>
#include <QList>
#include <QPair>

#include <functional>

class QProgressBar;

inline int em(const QWidget *w) { return w->fontMetrics().height(); }

// A white card with a small grey title.
class Card : public QFrame
{
    Q_OBJECT
public:
    explicit Card(const QString &title = {}, QWidget *parent = nullptr);
    class QVBoxLayout *body() const { return m_body; }

private:
    QVBoxLayout *m_body;
};

// A number on the dashboard: title, value, a line under it, and an optional progress bar.
class StatTile : public Card
{
    Q_OBJECT
public:
    explicit StatTile(const QString &title, QWidget *parent = nullptr);
    void set(const QString &value, const QString &sub, int progress = -1, const QColor &accent = QColor());

private:
    QLabel *m_value, *m_sub;
    QProgressBar *m_bar;
};

// Bars by month, labelled.
class BarChart : public QWidget
{
    Q_OBJECT
public:
    explicit BarChart(QWidget *parent = nullptr);
    void setBars(const QList<QPair<QString, qint64>> &bars, std::function<QString(qint64)> label);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QList<QPair<QString, qint64>> m_bars;
    std::function<QString(qint64)> m_label;
};

// A coloured pill: an invoice's status.
class Pill : public QLabel
{
    Q_OBJECT
public:
    explicit Pill(QWidget *parent = nullptr);
    void setStatus(const QString &text);
};

QString statusColor(const QString &statusText); // Draft, Sent, Overdue, Paid
QString moneyByCurrency(const QMap<QString, qint64> &amounts, const QString &home);
