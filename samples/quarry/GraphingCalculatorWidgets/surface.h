// The surface z = f(x, y) for the graphics chip: its geometry, the camera, and drawing both
// with QRhi (Metal, Vulkan, Direct3D or OpenGL ES, whichever the window uses). The Qt Quick
// and the Qt Widgets version of this sample share it. Lit as PeroxIDE's 3D View: two soft
// lights that stay with the viewer, a highlight, and a faint rim.
#pragma once

#include "expr.h"

#include <QColor>
#include <QList>
#include <QMatrix4x4>
#include <QPointF>
#include <QString>

#include <map>
#include <memory>

class QRhi;
class QRhiBuffer;
class QRhiCommandBuffer;
class QRhiGraphicsPipeline;
class QRhiRenderPassDescriptor;
class QRhiRenderTarget;
class QRhiShaderResourceBindings;

struct SurfaceGeometry // vertices are x y z, nx ny nz, r g b
{
    QList<float> vertices;
    QList<quint32> triangles; // the surface
    QList<quint32> lines;     // the box and the floor grid
    QString info;             // "x, y: −6 … 6    z: −1 … 1"
    int revision = 0;         // goes up with each one built

    static constexpr int N = 96;           // grid cells per side
    static constexpr float HEIGHT = 0.75f; // half the box's height (its width is 2)
    static SurfaceGeometry build(const QString &function, double range);
};

class SurfaceCamera
{
public:
    void reset() { *this = SurfaceCamera(); }
    void turn(double dx, double dy); // in pixels, as a drag
    void slide(double dx, double dy, const QSizeF &size);
    void zoom(double factor);
    QMatrix4x4 view() const;
    QMatrix4x4 projection(const QSizeF &size) const;
    // Where the names of the axes go, in a view of this size: x, y and z.
    QList<QPointF> axisNames(const QSizeF &size) const;

private:
    float m_yaw = -0.61f, m_pitch = 0.42f, m_zoom = 1.0f;
    QPointF m_pan; // in the view's units
};

class SurfacePainter
{
public:
    SurfacePainter();
    ~SurfacePainter();
    void initialize(QRhi *rhi, QRhiRenderTarget *target);
    // A transparent background shows what's behind it in Qt Quick; a widget needs an opaque one.
    void paint(QRhiCommandBuffer *cb, QRhiRenderTarget *target, const SurfaceGeometry &geometry, const SurfaceCamera &camera, const QColor &background);

private:
    struct Pipelines
    {
        std::unique_ptr<QRhiRenderPassDescriptor> pass;
        std::unique_ptr<QRhiGraphicsPipeline> triangles, lines;
    };
    QRhi *m_rhi = nullptr;
    // One set for each number of samples: it changes when the surface starts or stops moving.
    std::map<int, Pipelines> m_pipelines;
    std::unique_ptr<QRhiBuffer> m_vertices, m_triangles, m_lines, m_uniforms;
    std::unique_ptr<QRhiShaderResourceBindings> m_bindings;
    int m_uploaded = -1, m_triangleCount = 0, m_lineCount = 0;
};
