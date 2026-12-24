// A 3D scene for the graphics chip: points as balls, a lit mesh and lines; the camera; and
// drawing them with QRhi (Metal, Vulkan, Direct3D or OpenGL ES, whichever the window uses).
// The Qt Quick and the Qt Widgets versions of these samples share it. The geometry is sent to
// the chip once; turning the scene only moves the camera.
#pragma once

#include <QColor>
#include <QMatrix4x4>
#include <QSizeF>
#include <QVector3D>

#include <map>
#include <memory>
#include <vector>

class QRhi;
class QRhiBuffer;
class QRhiCommandBuffer;
class QRhiGraphicsPipeline;
class QRhiRenderPassDescriptor;
class QRhiRenderTarget;
class QRhiShaderResourceBindings;

struct Scene // shared, and never changed once made
{
    std::vector<float> points;      // x y z, then the color's 4 bytes as a float's bits
    float radius = 0;               // the balls'
    float shine = 0.28f;            // of the mesh's highlights: 0 dull
    std::vector<float> mesh;        // x y z, nx ny nz, color (as above): 7 floats a vertex
    std::vector<quint32> triangles;
    std::vector<float> lines;       // 7 floats a vertex, as the mesh's; no normal: not lit
    bool showPoints = true, showMesh = true;
    QVector3D low, high;            // the box around it all
    int revision = 0;               // another number for another scene

    QVector3D center() const { return (low + high) / 2; }
    float size() const { return qMax((high - low).length() / 2, 1e-6f); }
    static float color(int r, int g, int b); // 0..255, as the bits of a float
    void addVertex(std::vector<float> &to, const QVector3D &at, const QVector3D &normal, float color) const;
};

class SceneCamera
{
public:
    void fit(const Scene &scene, const QSizeF &size);
    void lookFrom(double yawDegrees, double pitchDegrees);
    void zoom(double factor, const Scene &scene);
    void turn(double dx, double dy); // in pixels, as a drag
    void slide(double dx, double dy, const QSizeF &size);
    QMatrix4x4 view() const;
    QMatrix4x4 projection(const Scene &scene, const QSizeF &size) const;

private:
    QVector3D direction() const; // from the target to the eye
    QVector3D m_target;
    float m_distance = 4, m_yaw = -0.96f, m_pitch = 0.49f;
};

class ScenePainter
{
public:
    ScenePainter();
    ~ScenePainter();
    void initialize(QRhi *rhi, QRhiRenderTarget *target);
    // A transparent background shows what's behind it in Qt Quick; a widget needs an opaque one.
    void paint(QRhiCommandBuffer *cb, QRhiRenderTarget *target, const Scene *scene, const SceneCamera &camera, const QColor &background);

private:
    struct Pipelines
    {
        std::unique_ptr<QRhiRenderPassDescriptor> pass;
        std::unique_ptr<QRhiGraphicsPipeline> points, mesh, lines;
    };
    QRhi *m_rhi = nullptr;
    // One set for each number of samples: it changes when the scene starts or stops moving.
    std::map<int, Pipelines> m_pipelines;
    std::unique_ptr<QRhiBuffer> m_uniforms, m_corners, m_points, m_mesh, m_triangles, m_lines;
    std::unique_ptr<QRhiShaderResourceBindings> m_bindings;
    bool m_cornersSent = false;
    int m_uploaded = -1;
};
