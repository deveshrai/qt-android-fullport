// The two drawn views: the profile to scale, and the flow (the section colored by Mach
// number, with Mach, p/pc and T/Tc along the nozzle below it).
#pragma once

#include "nozzle.h"

#include <QWidget>

class ProfileView : public QWidget
{
    Q_OBJECT

public:
    explicit ProfileView(QWidget *parent = nullptr);
    void setDesign(const Nozzle::Design &design);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Nozzle::Design m_design;
};

class FlowView : public QWidget
{
    Q_OBJECT

public:
    explicit FlowView(QWidget *parent = nullptr);
    void setDesign(const Nozzle::Design &design);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Nozzle::Design m_design;
};

// Mach number → color: blue, cyan, green, yellow, red.
QColor machColor(double m, double max);
