// A Scene in a Qt Quick window (QQuickRhiItem). Drag to turn, right-drag or Shift-drag to
// slide, scroll or pinch to zoom, double-click to see it all. scene.cpp draws it.
#pragma once

#include "scene.h"

#include <QQuickRhiItem>

class QTimer;

class SceneView : public QQuickRhiItem
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit SceneView(QQuickItem *parent = nullptr);

    void setScene(std::shared_ptr<const Scene> scene); // fits it when it has another size
    std::shared_ptr<const Scene> scene() const { return m_scene; }
    const SceneCamera &camera() const { return m_camera; }

    Q_INVOKABLE void fit();
    Q_INVOKABLE void lookFrom(qreal yawDegrees, qreal pitchDegrees); // and fit
    Q_INVOKABLE void zoomBy(qreal factor);
    Q_INVOKABLE void turnBy(qreal dx, qreal dy); // in pixels, as a drag
    Q_INVOKABLE void slideBy(qreal dx, qreal dy);

protected:
    QQuickRhiItemRenderer *createRenderer() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void moved();
    std::shared_ptr<const Scene> m_scene;
    SceneCamera m_camera;
    QPointF m_last;
    bool m_sliding = false, m_fitted = true; // until it's turned or zoomed by hand, it's fitted again as the view gets its size
    QTimer *m_still; // fires when the camera has stopped
};
