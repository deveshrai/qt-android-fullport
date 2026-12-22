#include "sceneview.h"

#include <QFile>
#include <QMouseEvent>
#include <QWheelEvent>
#include <rhi/qrhi.h> // QRhi: linked through Qt6::GuiPrivate

#include <algorithm>
#include <cmath>

namespace {

const float Fov = 35.0f; // degrees, vertically

QShader loadShader(const QString &name)
{
    QFile f(name);
    return f.open(QIODevice::ReadOnly) ? QShader::fromSerialized(f.readAll()) : QShader();
}

class SceneRenderer : public QQuickRhiItemRenderer
{
public:
    void initialize(QRhiCommandBuffer *) override
    {
        if (m_rhi != rhi() || m_sampleCount != renderTarget()->sampleCount()) {
            m_rhi = rhi();
            m_sampleCount = renderTarget()->sampleCount();
            m_pointsPipe.reset();
            m_uploaded = -1;
            m_pointBuf.reset();
            m_meshBuf.reset();
            m_triBuf.reset();
            m_lineBuf.reset();
            m_ubuf.reset();
        }
        if (m_pointsPipe)
            return;
        m_ubuf.reset(m_rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 128));
        m_ubuf->create();
        m_srb.reset(m_rhi->newShaderResourceBindings());
        m_srb->setBindings({QRhiShaderResourceBinding::uniformBuffer(
            0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage, m_ubuf.get())});
        m_srb->create();
        // The corners of a ball's square, as two triangles.
        static const float corners[12] = {-1, -1, 1, -1, 1, 1, -1, -1, 1, 1, -1, 1};
        m_cornerBuf.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof corners));
        m_cornerBuf->create();
        m_initialUpload = m_rhi->nextResourceUpdateBatch();
        m_initialUpload->uploadStaticBuffer(m_cornerBuf.get(), corners);

        auto make = [&](const QString &shader, const QRhiVertexInputLayout &layout, QRhiGraphicsPipeline::Topology topology) {
            std::unique_ptr<QRhiGraphicsPipeline> p(m_rhi->newGraphicsPipeline());
            p->setTopology(topology);
            p->setDepthTest(true);
            p->setDepthWrite(true);
            p->setDepthOp(QRhiGraphicsPipeline::LessOrEqual);
            p->setCullMode(QRhiGraphicsPipeline::None);
            p->setSampleCount(m_sampleCount);
            p->setShaderStages({{QRhiShaderStage::Vertex, loadShader(QStringLiteral(":/shaders/%1.vert.qsb").arg(shader))},
                                {QRhiShaderStage::Fragment, loadShader(QStringLiteral(":/shaders/%1.frag.qsb").arg(shader))}});
            p->setVertexInputLayout(layout);
            p->setShaderResourceBindings(m_srb.get());
            p->setRenderPassDescriptor(renderTarget()->renderPassDescriptor());
            p->create();
            return p;
        };
        QRhiVertexInputLayout points;
        points.setBindings({{2 * sizeof(float)}, {4 * sizeof(float), QRhiVertexInputBinding::PerInstance}});
        points.setAttributes({{0, 0, QRhiVertexInputAttribute::Float2, 0},
                              {1, 1, QRhiVertexInputAttribute::Float3, 0},
                              {1, 2, QRhiVertexInputAttribute::UNormByte4, 3 * sizeof(float)}});
        QRhiVertexInputLayout mesh;
        mesh.setBindings({{7 * sizeof(float)}});
        mesh.setAttributes({{0, 0, QRhiVertexInputAttribute::Float3, 0},
                            {0, 1, QRhiVertexInputAttribute::Float3, 3 * sizeof(float)},
                            {0, 2, QRhiVertexInputAttribute::UNormByte4, 6 * sizeof(float)}});
        m_pointsPipe = make(QStringLiteral("points"), points, QRhiGraphicsPipeline::Triangles);
        m_meshPipe = make(QStringLiteral("mesh"), mesh, QRhiGraphicsPipeline::Triangles);
        m_linesPipe = make(QStringLiteral("mesh"), mesh, QRhiGraphicsPipeline::Lines);
    }

    void synchronize(QQuickRhiItem *item) override
    {
        auto view = static_cast<SceneView *>(item);
        m_scene = view->scene();
        m_camera = view->camera(renderTarget()->pixelSize());
    }

    void render(QRhiCommandBuffer *cb) override
    {
        QRhiResourceUpdateBatch *u = m_rhi->nextResourceUpdateBatch();
        if (m_initialUpload) {
            u->merge(m_initialUpload);
            m_initialUpload->release();
            m_initialUpload = nullptr;
        }
        const Scene *s = m_scene.get();
        if (s && m_uploaded != s->revision) {
            m_uploaded = s->revision;
            auto upload = [&](std::unique_ptr<QRhiBuffer> &buf, QRhiBuffer::UsageFlags usage, const void *data, size_t bytes) {
                if (bytes == 0)
                    return;
                if (!buf || buf->size() < bytes) {
                    buf.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, usage, quint32(bytes)));
                    buf->create();
                }
                u->uploadStaticBuffer(buf.get(), 0, quint32(bytes), data);
            };
            upload(m_pointBuf, QRhiBuffer::VertexBuffer, s->points.data(), s->points.size() * sizeof(float));
            upload(m_meshBuf, QRhiBuffer::VertexBuffer, s->mesh.data(), s->mesh.size() * sizeof(float));
            upload(m_triBuf, QRhiBuffer::IndexBuffer, s->triangles.data(), s->triangles.size() * sizeof(quint32));
            upload(m_lineBuf, QRhiBuffer::VertexBuffer, s->lines.data(), s->lines.size() * sizeof(float));
        }
        const QMatrix4x4 mvp = m_rhi->clipSpaceCorrMatrix() * m_camera.viewProjection;
        float ub[32];
        std::copy(mvp.constData(), mvp.constData() + 16, ub);
        const QVector3D v[3] = {m_camera.right, m_camera.up, m_camera.light};
        for (int k = 0; k < 3; ++k) {
            ub[16 + k * 4] = v[k].x(); ub[17 + k * 4] = v[k].y(); ub[18 + k * 4] = v[k].z(); ub[19 + k * 4] = 0;
        }
        ub[28] = s ? s->radius : 0; ub[29] = ub[30] = ub[31] = 0;
        u->updateDynamicBuffer(m_ubuf.get(), 0, sizeof ub, ub);

        const QSize size = renderTarget()->pixelSize();
        cb->beginPass(renderTarget(), QColor(0, 0, 0, 0), {1.0f, 0}, u);
        const QRhiViewport viewport(0, 0, float(size.width()), float(size.height()));
        if (s && m_lineBuf && !s->lines.empty()) {
            cb->setGraphicsPipeline(m_linesPipe.get());
            cb->setViewport(viewport);
            cb->setShaderResources();
            const QRhiCommandBuffer::VertexInput in(m_lineBuf.get(), 0);
            cb->setVertexInput(0, 1, &in);
            cb->draw(quint32(s->lines.size() / 7));
        }
        if (s && s->showMesh && m_meshBuf && m_triBuf && !s->triangles.empty()) {
            cb->setGraphicsPipeline(m_meshPipe.get());
            cb->setViewport(viewport);
            cb->setShaderResources();
            const QRhiCommandBuffer::VertexInput in(m_meshBuf.get(), 0);
            cb->setVertexInput(0, 1, &in, m_triBuf.get(), 0, QRhiCommandBuffer::IndexUInt32);
            cb->drawIndexed(quint32(s->triangles.size()));
        }
        if (s && s->showPoints && m_pointBuf && !s->points.empty()) {
            cb->setGraphicsPipeline(m_pointsPipe.get());
            cb->setViewport(viewport);
            cb->setShaderResources();
            const QRhiCommandBuffer::VertexInput in[2] = {{m_cornerBuf.get(), 0}, {m_pointBuf.get(), 0}};
            cb->setVertexInput(0, 2, in);
            cb->draw(6, quint32(s->points.size() / 4));
        }
        cb->endPass();
    }

private:
    QRhi *m_rhi = nullptr;
    int m_sampleCount = 1;
    std::unique_ptr<QRhiBuffer> m_ubuf, m_cornerBuf, m_pointBuf, m_meshBuf, m_triBuf, m_lineBuf;
    std::unique_ptr<QRhiShaderResourceBindings> m_srb;
    std::unique_ptr<QRhiGraphicsPipeline> m_pointsPipe, m_meshPipe, m_linesPipe;
    QRhiResourceUpdateBatch *m_initialUpload = nullptr;
    std::shared_ptr<const Scene> m_scene;
    SceneView::Camera m_camera;
    int m_uploaded = -1;
};

} // namespace

SceneView::SceneView(QQuickItem *parent) : QQuickRhiItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAlphaBlending(true);
    setSampleCount(4);
}

QQuickRhiItemRenderer *SceneView::createRenderer() { return new SceneRenderer; }

void SceneView::setScene(std::shared_ptr<const Scene> scene)
{
    const bool first = !m_scene || (scene && scene->bounds.min != m_scene->bounds.min) || (scene && scene->bounds.max != m_scene->bounds.max);
    m_scene = std::move(scene);
    if (first)
        fit();
    update();
}

SceneView::Camera SceneView::camera(const QSize &pixels) const
{
    const float aspect = pixels.height() > 0 ? float(pixels.width()) / pixels.height() : 1.0f;
    const QVector3D dir(std::cos(m_pitch) * std::sin(m_yaw), -std::cos(m_pitch) * std::cos(m_yaw), std::sin(m_pitch));
    const QVector3D eye = m_target + dir * m_distance;
    QMatrix4x4 projection, view;
    const float radius = m_scene ? std::max(m_scene->bounds.radius(), 1e-6f) : 1;
    projection.perspective(Fov, aspect, std::max(m_distance - radius * 3, m_distance * 0.01f), m_distance + radius * 6);
    // Straight down, "up" on screen is +y.
    const QVector3D worldUp = std::abs(dir.z()) > 0.999f ? QVector3D(0, 1, 0) : QVector3D(0, 0, 1);
    view.lookAt(eye, m_target, worldUp);
    Camera c;
    c.viewProjection = projection * view;
    c.right = QVector3D::crossProduct(-dir, worldUp).normalized();
    c.up = QVector3D::crossProduct(c.right, -dir).normalized();
    c.light = (dir + c.up * 0.5f - c.right * 0.3f).normalized(); // from the viewer, a little above and left
    return c;
}

void SceneView::fit()
{
    if (!m_scene)
        return;
    const V3 c = m_scene->bounds.center();
    m_target = QVector3D(c[0], c[1], c[2]);
    const float radius = std::max(m_scene->bounds.radius(), 1e-6f);
    const float aspect = height() > 0 ? float(width() / height()) : 1.0f;
    const float half = qDegreesToRadians(Fov / 2);
    const float halfH = aspect < 1 ? std::atan(std::tan(half) * aspect) : half;
    m_distance = radius / std::sin(std::min(half, halfH)) * 1.05f;
    update();
}

void SceneView::lookFrom(qreal yawDegrees, qreal pitchDegrees)
{
    m_yaw = float(qDegreesToRadians(yawDegrees));
    m_pitch = float(qDegreesToRadians(std::clamp(pitchDegrees, -89.9, 89.9)));
    fit();
}

void SceneView::zoomBy(qreal factor)
{
    const float radius = m_scene ? std::max(m_scene->bounds.radius(), 1e-6f) : 1;
    m_distance = std::clamp(float(m_distance / factor), radius * 0.05f, radius * 20);
    update();
}

void SceneView::turnBy(qreal dx, qreal dy)
{
    m_yaw -= float(dx) * 0.008f;
    m_pitch = std::clamp(m_pitch + float(dy) * 0.008f, -1.55f, 1.55f);
    update();
}

void SceneView::slideBy(qreal dx, qreal dy)
{
    const Camera c = camera(size().toSize());
    const float unit = 2 * m_distance * std::tan(qDegreesToRadians(Fov / 2)) / float(std::max(1.0, height()));
    m_target += (-c.right * float(dx) + c.up * float(dy)) * unit;
    update();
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
    if (m_sliding) slideBy(d.x(), d.y());
    else turnBy(d.x(), d.y());
    event->accept();
}

void SceneView::mouseDoubleClickEvent(QMouseEvent *event)
{
    fit();
    event->accept();
}

void SceneView::wheelEvent(QWheelEvent *event)
{
    zoomBy(std::pow(1.0015, event->angleDelta().y()));
    event->accept();
}
