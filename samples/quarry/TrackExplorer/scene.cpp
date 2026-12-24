#include "scene.h"

#include <QFile>
#include <rhi/qrhi.h> // QRhi: linked through Qt's private Gui module

#include <algorithm>
#include <cmath>
#include <cstring>

static const float kFieldOfView = 35; // degrees, vertically

static QShader loadShader(const QString &name)
{
    QFile f(name);
    return f.open(QIODevice::ReadOnly) ? QShader::fromSerialized(f.readAll()) : QShader();
}

// --- Scene ---

float Scene::color(int r, int g, int b)
{
    const quint8 bytes[4] = {quint8(std::clamp(r, 0, 255)), quint8(std::clamp(g, 0, 255)), quint8(std::clamp(b, 0, 255)), 255};
    float bits;
    std::memcpy(&bits, bytes, 4);
    return bits;
}

void Scene::addVertex(std::vector<float> &to, const QVector3D &at, const QVector3D &normal, float color) const
{
    to.insert(to.end(), {at.x(), at.y(), at.z(), normal.x(), normal.y(), normal.z(), color});
}

// --- SceneCamera ---

QVector3D SceneCamera::direction() const
{
    return {std::cos(m_pitch) * std::sin(m_yaw), -std::cos(m_pitch) * std::cos(m_yaw), std::sin(m_pitch)};
}

QMatrix4x4 SceneCamera::view() const
{
    const QVector3D d = direction();
    QMatrix4x4 view;
    // Straight down, "up" on screen is +y.
    view.lookAt(m_target + d * m_distance, m_target, std::abs(d.z()) > 0.999f ? QVector3D(0, 1, 0) : QVector3D(0, 0, 1));
    return view;
}

QMatrix4x4 SceneCamera::projection(const Scene &scene, const QSizeF &size) const
{
    QMatrix4x4 projection;
    projection.perspective(kFieldOfView, size.height() > 0 ? float(size.width() / size.height()) : 1.0f,
                           std::max(m_distance - scene.size() * 3, m_distance * 0.01f), m_distance + scene.size() * 6);
    return projection;
}

void SceneCamera::fit(const Scene &scene, const QSizeF &size)
{
    m_target = scene.center();
    const float aspect = size.height() > 0 ? float(size.width() / size.height()) : 1.0f;
    const float half = qDegreesToRadians(kFieldOfView / 2), across = aspect < 1 ? std::atan(std::tan(half) * aspect) : half;
    m_distance = scene.size() / std::sin(std::min(half, across)) * 1.05f;
}

void SceneCamera::lookFrom(double yawDegrees, double pitchDegrees)
{
    m_yaw = float(qDegreesToRadians(yawDegrees));
    m_pitch = float(qDegreesToRadians(std::clamp(pitchDegrees, -89.9, 89.9)));
}

void SceneCamera::zoom(double factor, const Scene &scene)
{
    m_distance = std::clamp(float(m_distance / factor), scene.size() * 0.05f, scene.size() * 20);
}

void SceneCamera::turn(double dx, double dy)
{
    m_yaw -= float(dx) * 0.008f;
    m_pitch = std::clamp(m_pitch + float(dy) * 0.008f, -1.55f, 1.55f);
}

void SceneCamera::slide(double dx, double dy, const QSizeF &size)
{
    const QMatrix4x4 v = view();
    const QVector3D right = v.row(0).toVector3D(), up = v.row(1).toVector3D();
    const float unit = 2 * m_distance * std::tan(qDegreesToRadians(kFieldOfView / 2)) / float(std::max(1.0, size.height()));
    m_target += (up * float(dy) - right * float(dx)) * unit;
}

// --- ScenePainter ---

ScenePainter::ScenePainter() = default;
ScenePainter::~ScenePainter() = default;

void ScenePainter::initialize(QRhi *rhi, QRhiRenderTarget *target)
{
    if (m_rhi != rhi) { // another window, or its graphics were lost
        m_pipelines.clear();
        m_bindings.reset();
        for (auto *buffer : {&m_uniforms, &m_corners, &m_points, &m_mesh, &m_triangles, &m_lines})
            buffer->reset();
        m_uploaded = -1;
        m_cornersSent = false;
        m_rhi = rhi;
    }
    if (!m_uniforms) {
        m_uniforms.reset(m_rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 144));
        m_uniforms->create();
        m_bindings.reset(m_rhi->newShaderResourceBindings());
        m_bindings->setBindings({QRhiShaderResourceBinding::uniformBuffer(0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage, m_uniforms.get())});
        m_bindings->create();
        m_corners.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, 12 * sizeof(float)));
        m_corners->create();
    }
    const int samples = target->sampleCount();
    if (m_pipelines.count(samples))
        return;
    Pipelines &made = m_pipelines[samples];
    made.pass.reset(target->renderPassDescriptor()->newCompatibleRenderPassDescriptor());
    auto make = [&](const QString &shader, const QRhiVertexInputLayout &layout, QRhiGraphicsPipeline::Topology topology) {
        std::unique_ptr<QRhiGraphicsPipeline> p(m_rhi->newGraphicsPipeline());
        p->setTopology(topology);
        p->setDepthTest(true);
        p->setDepthWrite(true);
        p->setDepthOp(QRhiGraphicsPipeline::LessOrEqual);
        p->setCullMode(QRhiGraphicsPipeline::None);
        p->setSampleCount(samples);
        p->setShaderStages({{QRhiShaderStage::Vertex, loadShader(QStringLiteral(":/shaders/%1.vert.qsb").arg(shader))},
                            {QRhiShaderStage::Fragment, loadShader(QStringLiteral(":/shaders/%1.frag.qsb").arg(shader))}});
        p->setVertexInputLayout(layout);
        p->setShaderResourceBindings(m_bindings.get());
        p->setRenderPassDescriptor(made.pass.get());
        p->create();
        return p;
    };
    QRhiVertexInputLayout points, mesh;
    points.setBindings({{2 * sizeof(float)}, {4 * sizeof(float), QRhiVertexInputBinding::PerInstance}});
    points.setAttributes({{0, 0, QRhiVertexInputAttribute::Float2, 0},
                          {1, 1, QRhiVertexInputAttribute::Float3, 0},
                          {1, 2, QRhiVertexInputAttribute::UNormByte4, 3 * sizeof(float)}});
    mesh.setBindings({{7 * sizeof(float)}});
    mesh.setAttributes({{0, 0, QRhiVertexInputAttribute::Float3, 0},
                        {0, 1, QRhiVertexInputAttribute::Float3, 3 * sizeof(float)},
                        {0, 2, QRhiVertexInputAttribute::UNormByte4, 6 * sizeof(float)}});
    made.points = make(QStringLiteral("points"), points, QRhiGraphicsPipeline::Triangles);
    made.mesh = make(QStringLiteral("mesh"), mesh, QRhiGraphicsPipeline::Triangles);
    made.lines = make(QStringLiteral("mesh"), mesh, QRhiGraphicsPipeline::Lines);
}

void ScenePainter::paint(QRhiCommandBuffer *cb, QRhiRenderTarget *target, const Scene *scene, const SceneCamera &camera)
{
    QRhiResourceUpdateBatch *u = m_rhi->nextResourceUpdateBatch();
    if (!m_cornersSent) { // of a ball's square, as two triangles
        static const float corners[12] = {-1, -1, 1, -1, 1, 1, -1, -1, 1, 1, -1, 1};
        u->uploadStaticBuffer(m_corners.get(), corners);
        m_cornersSent = true;
    }
    if (scene && m_uploaded != scene->revision) {
        m_uploaded = scene->revision;
        auto upload = [&](std::unique_ptr<QRhiBuffer> &buffer, QRhiBuffer::UsageFlags usage, const void *data, size_t bytes) {
            if (bytes == 0)
                return;
            if (!buffer || buffer->size() < bytes) {
                buffer.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, usage, quint32(bytes)));
                buffer->create();
            }
            u->uploadStaticBuffer(buffer.get(), 0, quint32(bytes), data);
        };
        upload(m_points, QRhiBuffer::VertexBuffer, scene->points.data(), scene->points.size() * sizeof(float));
        upload(m_mesh, QRhiBuffer::VertexBuffer, scene->mesh.data(), scene->mesh.size() * sizeof(float));
        upload(m_triangles, QRhiBuffer::IndexBuffer, scene->triangles.data(), scene->triangles.size() * sizeof(quint32));
        upload(m_lines, QRhiBuffer::VertexBuffer, scene->lines.data(), scene->lines.size() * sizeof(float));
    }
    const QSize size = target->pixelSize();
    if (scene) {
        const QMatrix4x4 view = camera.view(), mvp = m_rhi->clipSpaceCorrMatrix() * camera.projection(*scene, size) * view;
        const float params[4] = {scene->radius, scene->shine, 0, 0};
        u->updateDynamicBuffer(m_uniforms.get(), 0, 64, mvp.constData());
        u->updateDynamicBuffer(m_uniforms.get(), 64, 64, view.constData());
        u->updateDynamicBuffer(m_uniforms.get(), 128, 16, params);
    }

    cb->beginPass(target, QColor(0, 0, 0, 0), {1.0f, 0}, u); // transparent: what's behind it shows
    const Pipelines &pipelines = m_pipelines.at(target->sampleCount());
    auto use = [&](QRhiGraphicsPipeline *pipeline) {
        cb->setGraphicsPipeline(pipeline);
        cb->setViewport({0, 0, float(size.width()), float(size.height())});
        cb->setShaderResources();
    };
    if (scene && m_lines && !scene->lines.empty()) {
        use(pipelines.lines.get());
        const QRhiCommandBuffer::VertexInput in(m_lines.get(), 0);
        cb->setVertexInput(0, 1, &in);
        cb->draw(quint32(scene->lines.size() / 7));
    }
    if (scene && scene->showMesh && m_mesh && m_triangles && !scene->triangles.empty()) {
        use(pipelines.mesh.get());
        const QRhiCommandBuffer::VertexInput in(m_mesh.get(), 0);
        cb->setVertexInput(0, 1, &in, m_triangles.get(), 0, QRhiCommandBuffer::IndexUInt32);
        cb->drawIndexed(quint32(scene->triangles.size()));
    }
    if (scene && scene->showPoints && m_points && !scene->points.empty()) {
        use(pipelines.points.get());
        const QRhiCommandBuffer::VertexInput in[2] = {{m_corners.get(), 0}, {m_points.get(), 0}};
        cb->setVertexInput(0, 2, in);
        cb->draw(6, quint32(scene->points.size() / 4));
    }
    cb->endPass();
}
