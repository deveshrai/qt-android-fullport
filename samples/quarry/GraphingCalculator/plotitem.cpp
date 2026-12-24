#include "plotitem.h"

#include <QMouseEvent>
#include <QWheelEvent>

#include <cmath>

PlotItem::PlotItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    m_graph.setFunction(0, QStringLiteral("sin(x)"));
    m_graph.setFunction(1, QStringLiteral("x^2/4 - 2"));
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::LeftButton);
}

void PlotItem::setFunction(int index, const QString &text)
{
    if (text == m_graph.function(index))
        return;
    m_graph.setFunction(index, text);
    emit functionsChanged();
    update();
}

void PlotItem::resetView()
{
    m_graph.resetView();
    update();
}

void PlotItem::zoomAt(qreal factor, qreal x, qreal y)
{
    m_graph.zoomAt(factor, {x, y}, size());
    update();
}

void PlotItem::mousePressEvent(QMouseEvent *event)
{
    m_last = event->position();
    event->accept();
}

void PlotItem::mouseMoveEvent(QMouseEvent *event)
{
    m_graph.pan(event->position() - m_last);
    m_last = event->position();
    update();
}

void PlotItem::mouseDoubleClickEvent(QMouseEvent *) { resetView(); }

void PlotItem::wheelEvent(QWheelEvent *event)
{
    const double delta = event->angleDelta().y() != 0 ? event->angleDelta().y() / 8.0 : event->pixelDelta().y();
    zoomAt(std::pow(1.0015, delta * 4), event->position().x(), event->position().y());
    event->accept();
}
