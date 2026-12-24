// The 3D surface z = f(x, y) in a Qt Quick scene. Drag to turn, right-drag or Shift-drag to
// slide, scroll or pinch to zoom, double-click to reset. surface.cpp makes and draws it; the
// surface is rebuilt only when the function changes, and turning it only moves the camera.
#pragma once

#include "surface.h"

#include <QQuickRhiItem>

class QTimer;

class SurfaceView : public QQuickRhiItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString expression READ expression WRITE setExpression NOTIFY functionChanged)
    Q_PROPERTY(QString info READ info NOTIFY functionChanged) // "x, y: −6 … 6    z: −1 … 1"
    // Where to put the names of the axes, x, y and z, in the item's coordinates.
    Q_PROPERTY(QList<QPointF> axisNames READ axisNames NOTIFY cameraChanged)

public:
    explicit SurfaceView(QQuickItem *parent = nullptr);

    QString expression() const { return m_function; }
    void setExpression(const QString &text);
    QString info() const { return m_geometry.info; }
    QList<QPointF> axisNames() const { return m_camera.axisNames(size()); }

    Q_INVOKABLE void resetView();
    Q_INVOKABLE void zoomBy(qreal factor);
    Q_INVOKABLE void slideBy(qreal dx, qreal dy);

    const SurfaceGeometry &geometry() const { return m_geometry; }
    const SurfaceCamera &camera() const { return m_camera; }

signals:
    void functionChanged();
    void cameraChanged();

protected:
    QQuickRhiItemRenderer *createRenderer() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void cameraMoved();

    QString m_function;
    SurfaceGeometry m_geometry;
    SurfaceCamera m_camera;
    QPointF m_last;
    bool m_sliding = false;
    QTimer *m_still; // fires when the camera has stopped
};
