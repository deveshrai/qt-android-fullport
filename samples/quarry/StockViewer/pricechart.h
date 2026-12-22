// Closing prices as a line with the area under it filled, the range's low and high marked,
// and dates along the bottom.
#pragma once
#include <QVariantList>
#include <QWidget>

class PriceChart : public QWidget
{
    Q_OBJECT
public:
    explicit PriceChart(QWidget *parent = nullptr);
    void setBars(const QVariantList &bars, bool rising);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVariantList m_bars;
    bool m_rising = true;
};
