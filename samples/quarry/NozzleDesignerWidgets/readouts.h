// Readings under each other: a label at the left, its number and unit at the right. In a form
// it's a QWidget promoted to Readouts.
#pragma once

#include <QList>
#include <QString>
#include <QWidget>

struct Reading
{
    QString label, value, unit;
    bool warn = false; // stands out
};

class Readouts : public QWidget
{
    Q_OBJECT

public:
    explicit Readouts(QWidget *parent = nullptr);
    void setReadings(const QList<Reading> &readings);
    void setEmptyText(const QString &text); // when there are none
    void setWarnColor(const QColor &color) { m_warn = color; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<Reading> m_readings;
    QString m_empty;
    QColor m_warn{0xfb, 0xbf, 0x24};
};
