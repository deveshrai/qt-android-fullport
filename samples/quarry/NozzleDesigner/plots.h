// The two drawn views: the profile to scale, and the flow (the section coloured by Mach
// number, with Mach, p/pc and T/Tc along the nozzle below it).
#pragma once

#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

class ProfileView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(qreal em MEMBER m_em NOTIFY emChanged)
public:
    using QQuickPaintedItem::QQuickPaintedItem;
    void paint(QPainter *p) override;
    void componentComplete() override;
signals:
    void emChanged();
private:
    qreal m_em = 16;
};

class FlowView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(qreal em MEMBER m_em NOTIFY emChanged)
public:
    using QQuickPaintedItem::QQuickPaintedItem;
    void paint(QPainter *p) override;
    void componentComplete() override;
signals:
    void emChanged();
private:
    qreal m_em = 16;
};

// Mach number → colour: blue, cyan, green, yellow, red.
QColor machColour(double m, double max);
