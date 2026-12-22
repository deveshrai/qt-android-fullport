// The model in 3D, drawn by the GPU (QQuickRhiItem: Metal, Vulkan, Direct3D or OpenGL ES,
// whichever the window uses): the mesh lit, a floor grid, and points as balls (unused here). Drag
// to turn, right-drag or Shift-drag to slide, scroll or pinch to zoom, double-click to see
// it all. Turning only changes the camera; the geometry is sent to the GPU once.
#pragma once

#include "geom.h"

#include <QMatrix4x4>
#include <QQuickRhiItem>
#include <QVector3D>

#include <memory>

// What to draw, made by the Scan (shared, never changed once made).
struct Scene
{
    std::vector<float> points;      // x y z, then the colour's 4 bytes as a float's bits
    float radius = 0;               // the balls'
    std::vector<float> mesh;        // x y z, nx ny nz, colour (as above): 7 floats a vertex
    std::vector<quint32> triangles;
    std::vector<float> lines;       // the floor grid: 7 floats a vertex, as the mesh's
    bool showPoints = true, showMesh = true;
    Bounds bounds;
    int revision = 0;
};

class SceneView : public QQuickRhiItem
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit SceneView(QQuickItem *parent = nullptr);

    void setScene(std::shared_ptr<const Scene> scene);
    std::shared_ptr<const Scene> scene() const { return m_scene; }
    struct Camera { QMatrix4x4 viewProjection; QVector3D right, up, light; };
    Camera camera(const QSize &pixels) const;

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

private:
    std::shared_ptr<const Scene> m_scene;
    QVector3D m_target;
    float m_distance = 4, m_yaw = -0.96f, m_pitch = 0.49f;
    QPointF m_last;
    bool m_sliding = false;
};
