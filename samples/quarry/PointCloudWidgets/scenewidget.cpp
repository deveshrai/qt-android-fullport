#include "scenewidget.h"

#include <QGestureEvent>
#include <QMouseEvent>
#include <QTimer>
#include <QWheelEvent>

#include <cmath>

static const int kSmooth = 4; // samples per pixel when it's still; one while it moves

SceneWidget::SceneWidget(QWidget *parent)
    : QRhiWidget(parent), m_still(new QTimer(this))
{
    setSampleCount(kSmooth);
    setCursor(Qt::SizeAllCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    grabGesture(Qt::PinchGesture);
    m_still->setSingleShot(true);
    m_still->setInterval(200);
    connect(m_still, &QTimer::timeout, this, [this] { setSampleCount(kSmooth); });
}

void SceneWidget::setScene(std::shared_ptr<const Scene> scene)
{
    const bool other = scene && (!m_scene || scene->low != m_scene->low || scene->high != m_scene->high);
    m_scene = std::move(scene);
    if (other)
        fit();
    update();
}

void SceneWidget::initialize(QRhiCommandBuffer *)
{
    if (!m_painter)
        m_painter = std::make_unique<ScenePainter>();
    m_painter->initialize(rhi(), renderTarget());
}

void SceneWidget::render(QRhiCommandBuffer *cb) { m_painter->paint(cb, renderTarget(), m_scene.get(), m_camera, m_background); }

void SceneWidget::releaseResources() { m_painter.reset(); }

// Smooth edges cost a large screen's graphics chip the most: they wait until it stops.
void SceneWidget::moved()
{
    setSampleCount(1);
    m_still->start();
    update();
}

void SceneWidget::fit()
{
    m_fitted = true;
    if (m_scene)
        m_camera.fit(*m_scene, size());
    moved();
}

void SceneWidget::lookFrom(double yawDegrees, double pitchDegrees)
{
    m_camera.lookFrom(yawDegrees, pitchDegrees);
    fit();
}

void SceneWidget::turnBy(double dx, double dy)
{
    m_camera.turn(dx, dy);
    moved();
}

void SceneWidget::mousePressEvent(QMouseEvent *event)
{
    m_last = event->position();
    m_sliding = event->button() != Qt::LeftButton || (event->modifiers() & Qt::ShiftModifier);
    emit touched();
}

void SceneWidget::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF d = event->position() - m_last;
    m_last = event->position();
    if (m_pinching)
        return;
    if (m_sliding) {
        m_fitted = false;
        m_camera.slide(d.x(), d.y(), size());
        moved();
    } else {
        turnBy(d.x(), d.y());
    }
}

void SceneWidget::mouseDoubleClickEvent(QMouseEvent *) { fit(); }

void SceneWidget::wheelEvent(QWheelEvent *event)
{
    m_fitted = false;
    if (m_scene)
        m_camera.zoom(std::pow(1.0015, event->angleDelta().y()), *m_scene);
    event->accept();
    moved();
}

void SceneWidget::resizeEvent(QResizeEvent *event)
{
    QRhiWidget::resizeEvent(event);
    if (m_fitted && m_scene)
        m_camera.fit(*m_scene, size());
}

bool SceneWidget::event(QEvent *event)
{
    if (event->type() != QEvent::Gesture)
        return QRhiWidget::event(event);
    const auto pinch = static_cast<QPinchGesture *>(static_cast<QGestureEvent *>(event)->gesture(Qt::PinchGesture));
    if (pinch && m_scene) {
        m_pinching = pinch->state() == Qt::GestureStarted || pinch->state() == Qt::GestureUpdated;
        m_fitted = false;
        m_camera.zoom(pinch->scaleFactor(), *m_scene);
        const QPointF d = pinch->centerPoint() - pinch->lastCenterPoint();
        if (pinch->state() == Qt::GestureUpdated)
            m_camera.slide(d.x(), d.y(), size());
        moved();
    }
    return true;
}
