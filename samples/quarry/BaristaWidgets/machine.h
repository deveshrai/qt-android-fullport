// The machine: its screen (what it's doing and for how long), the group head and portafilter,
// the stream in the color of what's pouring, the cup on the drip tray, and the gauges.
#pragma once

#include "cup.h"

#include <QWidget>

class QPushButton;

class Machine : public QWidget
{
    Q_OBJECT
public:
    explicit Machine(QWidget *parent = nullptr);

    struct State
    {
        QString status, detail;
        double elapsed = 0, progress = 0; // seconds; 0..1
        bool busy = false;
        QColor stream;                    // invalid: nothing pours
        CupState cup;
        double water = 1, beans = 1;
    };
    void setState(const State &state);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void refill();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    bool roomy() const; // Refill beside the gauges, or under them
    State m_state;
    QPushButton *m_refill;
};
