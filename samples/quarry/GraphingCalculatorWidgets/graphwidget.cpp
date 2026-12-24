#include "graphwidget.h"

#include <QGestureEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

#include <cmath>

GraphWidget::GraphWidget(QWidget *parent)
    : QWidget(parent)
{
    setCursor(Qt::SizeAllCursor);
    grabGesture(Qt::PinchGesture);
}

bool GraphWidget::setFunction(int index, const QString &text)
{
    m_graph.setFunction(index, text);
    update();
    return !m_graph.hasError(index);
}

void GraphWidget::resetView()
{
    m_graph.resetView();
    update();
}

void GraphWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath box;
    box.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
    p.fillPath(box, QColor(0x0a, 0x0d, 0x12));
    p.save();
    p.setClipPath(box);
    m_graph.paint(&p, size());
    p.restore();
    p.setPen(QColor(255, 255, 255, 13));
    p.drawPath(box);
}

void GraphWidget::mousePressEvent(QMouseEvent *event) { m_last = event->position(); }

void GraphWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_pinching)
        m_graph.pan(event->position() - m_last);
    m_last = event->position();
    update();
}

void GraphWidget::mouseDoubleClickEvent(QMouseEvent *) { resetView(); }

void GraphWidget::wheelEvent(QWheelEvent *event)
{
    const double delta = event->angleDelta().y() != 0 ? event->angleDelta().y() / 8.0 : event->pixelDelta().y();
    m_graph.zoomAt(std::pow(1.0015, delta * 4), event->position(), size());
    event->accept();
    update();
}

bool GraphWidget::event(QEvent *event)
{
    if (event->type() != QEvent::Gesture)
        return QWidget::event(event);
    if (const auto pinch = static_cast<QPinchGesture *>(static_cast<QGestureEvent *>(event)->gesture(Qt::PinchGesture))) {
        m_pinching = pinch->state() == Qt::GestureStarted || pinch->state() == Qt::GestureUpdated;
        m_graph.zoomAt(pinch->scaleFactor(), mapFromGlobal(pinch->centerPoint()), size());
        update();
    }
    return true;
}
