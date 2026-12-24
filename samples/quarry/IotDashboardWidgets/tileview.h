// One tile: a value with its recent history, a gauge, a switch, a slider, or text.
#pragma once

#include "kit.h"

#include <QVariantMap>

class QSlider;

// A line through the values so far, or an arc from low to high.
class Plot : public QWidget
{
    Q_OBJECT
public:
    explicit Plot(QWidget *parent = nullptr);
    void showHistory(const QVariantList &values, const QColor &color);
    void showGauge(double share, const QString &text, const QColor &color); // share: 0..1

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<double> m_values;
    double m_share = -1; // under 0: the history
    QString m_text;
    QColor m_color;
};

class TileView : public Card
{
    Q_OBJECT
public:
    explicit TileView(QWidget *parent = nullptr);
    void setTile(const QVariantMap &tile);
    QVariantMap tile() const { return m_tile; }
    QSize sizeHint() const override;

signals:
    void edit();
    void command(const QVariant &value);

private:
    void showValue(double value);
    QVariantMap m_tile;
    Dot *m_dot;
    QLabel *m_big, *m_text;
    ElideLabel *m_title, *m_alert, *m_topic;
    Plot *m_plot;
    Switch *m_switch;
    QSlider *m_slider;
};
