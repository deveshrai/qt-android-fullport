// Closing prices with the area under the line filled, and the prices at the side.
// In mainwindow.ui it's a QWidget promoted to PriceChart.
#pragma once

#include <QVariantList>
#include <QWidget>

class PriceChart : public QWidget
{
    Q_OBJECT

public:
    explicit PriceChart(QWidget *parent = nullptr);
    void setBars(const QVariantList &bars); // StockData's, oldest first

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<double> m_closes;
    QList<qint64> m_times;
};
