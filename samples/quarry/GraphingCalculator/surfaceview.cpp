#include "surfaceview.h"

#include <QMouseEvent>
#include <QTimer>
#include <QWheelEvent>

#include <cmath>

namespace {

class SurfaceRenderer : public QQuickRhiItemRenderer // on the scene graph's thread
{
public:
    void initialize(QRhiCommandBuffer *) override { m_painter.initialize(rhi(), renderTarget()); }
    void synchronize(QQuickRhiItem *item) override
    {
        const auto view = static_cast<SurfaceView *>(item);
        m_geometry = view->geometry(); // implicitly shared: no copy unless it changed
        m_camera = view->camera();
    }
    void render(QRhiCommandBuffer *cb) override { m_painter.paint(cb, renderTarget(), m_geometry, m_camera, Qt::transparent); }

private:
    SurfacePainter m_painter;
    SurfaceGeometry m_geometry;
    SurfaceCamera m_camera;
};

constexpr int kSmooth = 4; // samples per pixel when it's still; one while it moves

} // namespace

SurfaceView::SurfaceView(QQuickItem *parent)
    : QQuickRhiItem(parent), m_still(new QTimer(this))
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAlphaBlending(true);
    setSampleCount(kSmooth);
    m_geometry = SurfaceGeometry::build(m_function, 6);
    m_still->setSingleShot(true);
    m_still->setInterval(200);
    connect(m_still, &QTimer::timeout, this, [this] { setSampleCount(kSmooth); });
}

QQuickRhiItemRenderer *SurfaceView::createRenderer() { return new SurfaceRenderer; }

void SurfaceView::setExpression(const QString &text)
{
    if (text == m_function)
        return;
    m_function = text;
    m_geometry = SurfaceGeometry::build(text, 6);
    emit functionChanged();
    update();
}

// Smooth edges cost a large screen's graphics chip the most: they wait until it stops.
void SurfaceView::cameraMoved()
{
    setSampleCount(1);
    m_still->start();
    emit cameraChanged();
    update();
}

void SurfaceView::resetView()
{
    m_camera.reset();
    cameraMoved();
}

void SurfaceView::zoomBy(qreal factor)
{
    m_camera.zoom(factor);
    cameraMoved();
}

void SurfaceView::slideBy(qreal dx, qreal dy)
{
    m_camera.slide(dx, dy, size());
    cameraMoved();
}

void SurfaceView::mousePressEvent(QMouseEvent *event)
{
    m_last = event->position();
    m_sliding = event->button() != Qt::LeftButton || (event->modifiers() & Qt::ShiftModifier);
    event->accept();
}

void SurfaceView::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF d = event->position() - m_last;
    m_last = event->position();
    if (m_sliding)
        m_camera.slide(d.x(), d.y(), size());
    else
        m_camera.turn(d.x(), d.y());
    cameraMoved();
}

void SurfaceView::mouseDoubleClickEvent(QMouseEvent *) { resetView(); }

void SurfaceView::wheelEvent(QWheelEvent *event)
{
    const double delta = event->angleDelta().y() != 0 ? event->angleDelta().y() / 8.0 : event->pixelDelta().y();
    zoomBy(std::pow(1.0015, delta * 4));
    event->accept();
}

void SurfaceView::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickRhiItem::geometryChange(newGeometry, oldGeometry);
    emit cameraChanged();
    update();
}
