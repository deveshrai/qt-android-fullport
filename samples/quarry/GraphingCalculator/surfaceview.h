// The 3D surface z = f(x, y), drawn by the GPU (QQuickRhiItem: Metal, Vulkan, Direct3D or
// OpenGL ES, whichever the window uses), coloured by height inside a box, as PeroxIDE's
// 3D View draws it. Drag to turn, right-drag or Shift-drag to slide, scroll or pinch to
// zoom, double-click to reset. The surface is rebuilt only when the function changes;
// turning it only changes the camera, so it stays smooth on a phone.
#pragma once

#include "expr.h"

#include <QQuickRhiItem>
#include <QPointF>
#include <QVector3D>

#include <optional>

class SurfaceView : public QQuickRhiItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString expression READ expression WRITE setExpression NOTIFY functionChanged)
    Q_PROPERTY(double range READ range WRITE setRange NOTIFY functionChanged)
    // "x, y: −6 … 6    z: −1 … 1"
    Q_PROPERTY(QString info READ info NOTIFY functionChanged)
    // Where to put the axis names, in the item's coordinates.
    Q_PROPERTY(QPointF xLabel READ xLabel NOTIFY cameraChanged)
    Q_PROPERTY(QPointF yLabel READ yLabel NOTIFY cameraChanged)
    Q_PROPERTY(QPointF zLabel READ zLabel NOTIFY cameraChanged)

public:
    explicit SurfaceView(QQuickItem *parent = nullptr);

    QString expression() const { return m_function; }
    void setExpression(const QString &text);
    double range() const { return m_range; }
    void setRange(double range);
    QString info() const { return m_info; }
    QPointF xLabel() const { return m_labels[0]; }
    QPointF yLabel() const { return m_labels[1]; }
    QPointF zLabel() const { return m_labels[2]; }

    Q_INVOKABLE void resetView();
    Q_INVOKABLE void zoomBy(qreal factor);
    Q_INVOKABLE void turnBy(qreal dx, qreal dy); // in pixels, as a drag
    Q_INVOKABLE void slideBy(qreal dx, qreal dy);

    // For the renderer. Vertices are x y z, nx ny nz, r g b.
    struct Geometry
    {
        QList<float> vertices;
        QList<quint32> triangles; // the surface
        QList<quint32> lines;     // the box and the floor grid
        int revision = 0;
    };
    const Geometry &geometry() const { return m_geometry; }
    QMatrix4x4 viewProjection(const QSize &pixels) const;

    static constexpr int N = 96;          // grid cells per side
    static constexpr float HEIGHT = 0.75f; // half the box's height (its width is 2)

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
    void rebuild();
    void cameraMoved();

    QString m_function;
    double m_range = 6;
    QString m_info;
    Geometry m_geometry;
    float m_yaw = -0.75f, m_pitch = 0.55f, m_zoom = 1.0f;
    QPointF m_pan; // in the view's units
    QPointF m_last;
    bool m_sliding = false;
    QPointF m_labels[3];
};
