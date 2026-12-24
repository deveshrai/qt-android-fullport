#include "surfacewidget.h"

#include <QGestureEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QTimer>
#include <QWheelEvent>

#include <cmath>

static const int kSmooth = 4; // samples per pixel when it's still; one while it moves

SurfaceWidget::SurfaceWidget(QWidget *parent)
    : QRhiWidget(parent), m_still(new QTimer(this)), m_info(new QLabel(this))
{
    setSampleCount(kSmooth);
    setCursor(Qt::SizeAllCursor);
    grabGesture(Qt::PinchGesture);
    m_still->setSingleShot(true);
    m_still->setInterval(200);
    connect(m_still, &QTimer::timeout, this, [this] { setSampleCount(kSmooth); });
    for (const char *name : {"x", "y", "z"})
        m_axes << new QLabel(QLatin1String(name), this);
    for (QLabel *l : QList<QLabel *>{m_info} + m_axes) {
        l->setAttribute(Qt::WA_TransparentForMouseEvents);
        l->setStyleSheet(QStringLiteral("color: #7f8aa0; background: transparent;"));
    }
    setFunction({});
}

bool SurfaceWidget::setFunction(const QString &text)
{
    m_geometry = SurfaceGeometry::build(text, 6);
    m_info->setText(m_geometry.info);
    m_info->adjustSize();
    placeLabels();
    update();
    return !m_geometry.info.isEmpty() || text.trimmed().isEmpty();
}

void SurfaceWidget::initialize(QRhiCommandBuffer *)
{
    if (!m_painter)
        m_painter = std::make_unique<SurfacePainter>();
    m_painter->initialize(rhi(), renderTarget());
}

void SurfaceWidget::render(QRhiCommandBuffer *cb) { m_painter->paint(cb, renderTarget(), m_geometry, m_camera, QColor(0x0a, 0x0d, 0x12)); }

void SurfaceWidget::releaseResources() { m_painter.reset(); }

// Smooth edges cost a large screen's graphics chip the most: they wait until it stops.
void SurfaceWidget::cameraMoved()
{
    setSampleCount(1);
    m_still->start();
    placeLabels();
    update();
}

void SurfaceWidget::placeLabels()
{
    m_info->move(14, height() - m_info->height() - 12);
    const QList<QPointF> at = m_camera.axisNames(size());
    for (int i = 0; i < m_axes.size(); ++i)
        m_axes.at(i)->move(at.at(i).toPoint() - m_axes.at(i)->rect().center());
}

void SurfaceWidget::resetView()
{
    m_camera.reset();
    cameraMoved();
}

void SurfaceWidget::mousePressEvent(QMouseEvent *event)
{
    m_last = event->position();
    m_sliding = event->button() != Qt::LeftButton || (event->modifiers() & Qt::ShiftModifier);
}

void SurfaceWidget::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF d = event->position() - m_last;
    m_last = event->position();
    if (m_pinching)
        return;
    if (m_sliding)
        m_camera.slide(d.x(), d.y(), size());
    else
        m_camera.turn(d.x(), d.y());
    cameraMoved();
}

void SurfaceWidget::mouseDoubleClickEvent(QMouseEvent *) { resetView(); }

void SurfaceWidget::wheelEvent(QWheelEvent *event)
{
    const double delta = event->angleDelta().y() != 0 ? event->angleDelta().y() / 8.0 : event->pixelDelta().y();
    m_camera.zoom(std::pow(1.0015, delta * 4));
    event->accept();
    cameraMoved();
}

void SurfaceWidget::resizeEvent(QResizeEvent *event)
{
    QRhiWidget::resizeEvent(event);
    placeLabels();
}

bool SurfaceWidget::event(QEvent *event)
{
    if (event->type() != QEvent::Gesture)
        return QRhiWidget::event(event);
    if (const auto pinch = static_cast<QPinchGesture *>(static_cast<QGestureEvent *>(event)->gesture(Qt::PinchGesture))) {
        m_pinching = pinch->state() == Qt::GestureStarted || pinch->state() == Qt::GestureUpdated;
        const QPointF moved = pinch->centerPoint() - pinch->lastCenterPoint();
        m_camera.zoom(pinch->scaleFactor());
        if (pinch->state() == Qt::GestureUpdated)
            m_camera.slide(moved.x(), moved.y(), size());
        cameraMoved();
    }
    return true;
}
