// A drink on the menu: its cup as it would come with the current options, name, note, price.
#pragma once

#include "cup.h"

#include <QAbstractButton>

class DrinkTile : public QAbstractButton
{
    Q_OBJECT
public:
    explicit DrinkTile(const Drink &drink, QWidget *parent = nullptr);
    void setOptions(const Options &options);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    Drink m_drink;
    CupState m_cup;
    QString m_price;
};
