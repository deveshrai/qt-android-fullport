#include "sceneview.h"

#include <QMouseEvent>
#include <QTimer>
#include <QWheelEvent>

#include <cmath>

namespace {

class SceneRenderer : public QQuickRhiItemRenderer // on the scene graph's thread
{
public:
    void initialize(QRhiCommandBuffer *) override { m_painter.initialize(rhi(), renderTarget()); }
    void synchronize(QQuickRhiItem *item) override
    {
        const auto view = static_cast<SceneView *>(item);
        m_scene = view->scene();
        m_camera = view->camera();
    }
    void render(QRhiCommandBuffer *cb) override { m_painter.paint(cb, renderTarget(), m_scene.get(), m_camera, Qt::transparent); }

private:
    ScenePainter m_painter;
    std::shared_ptr<const Scene> m_scene;
    SceneCamera m_camera;
};

constexpr int kSmooth = 4; // samples per pixel when it's still; one while it moves

} // namespace

SceneView::SceneView(QQuickItem *parent)
    : QQuickRhiItem(parent), m_still(new QTimer(this))
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAlphaBlending(true);
    setSampleCount(kSmooth);
    m_still->setSingleShot(true);
    m_still->setInterval(200);
    connect(m_still, &QTimer::timeout, this, [this] { setSampleCount(kSmooth); });
}

QQuickRhiItemRenderer *SceneView::createRenderer() { return new SceneRenderer; }

void SceneView::setScene(std::shared_ptr<const Scene> scene)
{
    const bool other = scene && (!m_scene || scene->low != m_scene->low || scene->high != m_scene->high);
    m_scene = std::move(scene);
    if (other)
        fit();
    update();
}

// Smooth edges cost a large screen's graphics chip the most: they wait until it stops.
void SceneView::moved()
{
    setSampleCount(1);
    m_still->start();
    update();
}

void SceneView::fit()
{
    m_fitted = true;
    if (m_scene)
        m_camera.fit(*m_scene, size());
    moved();
}

void SceneView::lookFrom(qreal yawDegrees, qreal pitchDegrees)
{
    m_camera.lookFrom(yawDegrees, pitchDegrees);
    fit();
}

void SceneView::zoomBy(qreal factor)
{
    m_fitted = false;
    if (m_scene)
        m_camera.zoom(factor, *m_scene);
    moved();
}

void SceneView::turnBy(qreal dx, qreal dy)
{
    m_camera.turn(dx, dy);
    moved();
}

void SceneView::slideBy(qreal dx, qreal dy)
{
    m_fitted = false;
    m_camera.slide(dx, dy, size());
    moved();
}

void SceneView::mousePressEvent(QMouseEvent *event)
{
    m_last = event->position();
    m_sliding = event->button() != Qt::LeftButton || (event->modifiers() & Qt::ShiftModifier);
    event->accept();
}

void SceneView::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF d = event->position() - m_last;
    m_last = event->position();
    if (m_sliding)
        slideBy(d.x(), d.y());
    else
        turnBy(d.x(), d.y());
}

void SceneView::mouseDoubleClickEvent(QMouseEvent *) { fit(); }

void SceneView::wheelEvent(QWheelEvent *event)
{
    zoomBy(std::pow(1.0015, event->angleDelta().y()));
    event->accept();
}

void SceneView::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickRhiItem::geometryChange(newGeometry, oldGeometry);
    if (m_fitted && m_scene)
        m_camera.fit(*m_scene, newGeometry.size());
    update();
}
