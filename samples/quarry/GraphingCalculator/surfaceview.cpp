#include "surfaceview.h"

#include <QFile>
#include <QMouseEvent>
#include <QWheelEvent>
#include <rhi/qrhi.h> // QRhi: linked through Qt6::GuiPrivate

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

namespace {

constexpr int kStride = 9; // floats per vertex: position, normal, colour

// Height → colour, from deep indigo through magenta to warm yellow (as the 2D graph's).
QVector3D ramp(double t)
{
    static const float stops[5][3] = {
        {40, 30, 120}, {110, 50, 190}, {210, 70, 150}, {250, 140, 80}, {250, 225, 110}};
    t = std::clamp(t, 0.0, 1.0) * 4;
    const int i = std::min(int(std::floor(t)), 3);
    const float f = float(t - i);
    QVector3D c;
    for (int k = 0; k < 3; ++k)
        c[k] = (stops[i][k] + (stops[i + 1][k] - stops[i][k]) * f) / 255.0f;
    return c;
}

QString formatNumber(double v)
{
    return QString::fromStdString(expr::format(v));
}

QShader loadShader(const QString &name)
{
    QFile f(name);
    return f.open(QIODevice::ReadOnly) ? QShader::fromSerialized(f.readAll()) : QShader();
}

class SurfaceRenderer : public QQuickRhiItemRenderer
{
public:
    void initialize(QRhiCommandBuffer *) override
    {
        if (m_rhi != rhi()) {
            m_rhi = rhi();
            m_triangles.reset();
            m_lines.reset();
            m_uploaded = -1;
        }
        if (m_sampleCount != renderTarget()->sampleCount()) {
            m_sampleCount = renderTarget()->sampleCount();
            m_triangles.reset();
            m_lines.reset();
        }
        if (m_triangles)
            return;
        if (!m_ubuf) {
            m_ubuf.reset(m_rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 80));
            m_ubuf->create();
            m_srb.reset(m_rhi->newShaderResourceBindings());
            m_srb->setBindings({QRhiShaderResourceBinding::uniformBuffer(
                0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage,
                m_ubuf.get())});
            m_srb->create();
        }
        const QShader vs = loadShader(QStringLiteral(":/shaders/surface.vert.qsb"));
        const QShader fs = loadShader(QStringLiteral(":/shaders/surface.frag.qsb"));
        QRhiVertexInputLayout layout;
        layout.setBindings({{kStride * sizeof(float)}});
        layout.setAttributes({{0, 0, QRhiVertexInputAttribute::Float3, 0},
                              {0, 1, QRhiVertexInputAttribute::Float3, 3 * sizeof(float)},
                              {0, 2, QRhiVertexInputAttribute::Float3, 6 * sizeof(float)}});
        auto make = [&](QRhiGraphicsPipeline::Topology topology, bool writeDepth) {
            std::unique_ptr<QRhiGraphicsPipeline> p(m_rhi->newGraphicsPipeline());
            p->setTopology(topology);
            p->setDepthTest(true);
            p->setDepthWrite(writeDepth);
            p->setDepthOp(QRhiGraphicsPipeline::LessOrEqual);
            p->setCullMode(QRhiGraphicsPipeline::None);
            p->setSampleCount(m_sampleCount);
            p->setShaderStages({{QRhiShaderStage::Vertex, vs}, {QRhiShaderStage::Fragment, fs}});
            p->setVertexInputLayout(layout);
            p->setShaderResourceBindings(m_srb.get());
            p->setRenderPassDescriptor(renderTarget()->renderPassDescriptor());
            p->create();
            return p;
        };
        m_triangles = make(QRhiGraphicsPipeline::Triangles, true);
        m_lines = make(QRhiGraphicsPipeline::Lines, false);
    }

    void synchronize(QQuickRhiItem *item) override
    {
        auto view = static_cast<SurfaceView *>(item);
        m_geometry = view->geometry(); // implicitly shared: no copy unless it changed
        m_viewProjection = view->viewProjection(renderTarget()->pixelSize());
    }

    void render(QRhiCommandBuffer *cb) override
    {
        QRhiResourceUpdateBatch *u = m_rhi->nextResourceUpdateBatch();
        if (m_uploaded != m_geometry.revision) {
            m_uploaded = m_geometry.revision;
            m_triangleCount = int(m_geometry.triangles.size());
            m_lineCount = int(m_geometry.lines.size());
            auto upload = [&](std::unique_ptr<QRhiBuffer> &buf, QRhiBuffer::UsageFlags usage,
                              const void *data, qsizetype bytes) {
                if (bytes == 0)
                    return;
                if (!buf || buf->size() < bytes) {
                    buf.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, usage, quint32(bytes)));
                    buf->create();
                }
                u->uploadStaticBuffer(buf.get(), 0, quint32(bytes), data);
            };
            upload(m_vbuf, QRhiBuffer::VertexBuffer, m_geometry.vertices.constData(),
                   m_geometry.vertices.size() * qsizetype(sizeof(float)));
            upload(m_tbuf, QRhiBuffer::IndexBuffer, m_geometry.triangles.constData(),
                   m_geometry.triangles.size() * qsizetype(sizeof(quint32)));
            upload(m_lbuf, QRhiBuffer::IndexBuffer, m_geometry.lines.constData(),
                   m_geometry.lines.size() * qsizetype(sizeof(quint32)));
        }
        const QMatrix4x4 mvp = m_rhi->clipSpaceCorrMatrix() * m_viewProjection;
        u->updateDynamicBuffer(m_ubuf.get(), 0, 64, mvp.constData());
        const QVector3D light = QVector3D(-0.45f, -0.35f, 0.82f).normalized();
        const float l[4] = {light.x(), light.y(), light.z(), 0};
        u->updateDynamicBuffer(m_ubuf.get(), 64, 16, l);

        const QSize size = renderTarget()->pixelSize();
        // Transparent: the plot's rounded background shows through.
        cb->beginPass(renderTarget(), QColor(0, 0, 0, 0), {1.0f, 0}, u);
        if (m_vbuf && m_geometry.vertices.size() > 0) {
            const QRhiCommandBuffer::VertexInput input(m_vbuf.get(), 0);
            if (m_lineCount > 0) {
                cb->setGraphicsPipeline(m_lines.get());
                cb->setViewport({0, 0, float(size.width()), float(size.height())});
                cb->setShaderResources();
                cb->setVertexInput(0, 1, &input, m_lbuf.get(), 0, QRhiCommandBuffer::IndexUInt32);
                cb->drawIndexed(quint32(m_lineCount));
            }
            if (m_triangleCount > 0) {
                cb->setGraphicsPipeline(m_triangles.get());
                cb->setViewport({0, 0, float(size.width()), float(size.height())});
                cb->setShaderResources();
                cb->setVertexInput(0, 1, &input, m_tbuf.get(), 0, QRhiCommandBuffer::IndexUInt32);
                cb->drawIndexed(quint32(m_triangleCount));
            }
        }
        cb->endPass();
    }

private:
    QRhi *m_rhi = nullptr;
    int m_sampleCount = 1;
    std::unique_ptr<QRhiBuffer> m_vbuf, m_tbuf, m_lbuf, m_ubuf;
    std::unique_ptr<QRhiShaderResourceBindings> m_srb;
    std::unique_ptr<QRhiGraphicsPipeline> m_triangles, m_lines;
    SurfaceView::Geometry m_geometry;
    QMatrix4x4 m_viewProjection;
    int m_uploaded = -1, m_triangleCount = 0, m_lineCount = 0;
};

std::u32string toU32(const QString &text)
{
    const QList<uint> ucs4 = text.toUcs4();
    return std::u32string(reinterpret_cast<const char32_t *>(ucs4.constData()), size_t(ucs4.size()));
}

} // namespace

SurfaceView::SurfaceView(QQuickItem *parent)
    : QQuickRhiItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAlphaBlending(true);
    setSampleCount(4);
    rebuild();
}

QQuickRhiItemRenderer *SurfaceView::createRenderer()
{
    return new SurfaceRenderer;
}

void SurfaceView::setExpression(const QString &text)
{
    if (text == m_function)
        return;
    m_function = text;
    rebuild();
}

void SurfaceView::setRange(double range)
{
    if (range <= 0 || range == m_range)
        return;
    m_range = range;
    rebuild();
}

void SurfaceView::rebuild()
{
    Geometry g;
    g.revision = m_geometry.revision + 1;
    std::optional<expr::Node> e;
    if (!m_function.trimmed().isEmpty()) {
        expr::Parsed p = expr::parse(toU32(m_function.trimmed()));
        if (p.ok)
            e = std::move(p.node);
    }
    double lo = -1, hi = 1;
    if (e) {
        // Sample, and find the height range.
        std::vector<double> z((N + 1) * (N + 1));
        lo = std::numeric_limits<double>::infinity();
        hi = -lo;
        for (int j = 0; j <= N; ++j) {
            for (int i = 0; i <= N; ++i) {
                expr::Env env;
                env.x = -m_range + 2 * m_range * i / N;
                env.y = -m_range + 2 * m_range * j / N;
                const double v = e->eval(env);
                if (std::isfinite(v)) {
                    lo = std::min(lo, v);
                    hi = std::max(hi, v);
                }
                z[j * (N + 1) + i] = v;
            }
        }
        if (!std::isfinite(lo)) {
            lo = -1;
            hi = 1;
        }
        if (hi - lo < 1e-9) {
            lo -= 1;
            hi += 1;
        }
        auto height = [&](int i, int j) {
            const double v = z[j * (N + 1) + i];
            return std::isfinite(v) ? float(-HEIGHT + 2 * HEIGHT * (v - lo) / (hi - lo))
                                    : std::numeric_limits<float>::quiet_NaN();
        };
        const float step = 2.0f / N;
        g.vertices.reserve((N + 1) * (N + 1) * kStride);
        for (int j = 0; j <= N; ++j) {
            for (int i = 0; i <= N; ++i) {
                const float h = height(i, j);
                // The slope from the neighbours that exist (one-sided at edges and holes).
                auto slope = [&](int i0, int j0, int i1, int j1) {
                    const float a = height(i0, j0), b = height(i1, j1);
                    if (std::isfinite(a) && std::isfinite(b))
                        return (b - a) / (step * std::max(std::abs(i1 - i0), std::abs(j1 - j0)));
                    return std::numeric_limits<float>::quiet_NaN();
                };
                auto either = [](float a, float b, float c) {
                    return std::isfinite(a) ? a : std::isfinite(b) ? b : std::isfinite(c) ? c : 0.0f;
                };
                const float dx = either(slope(std::max(i - 1, 0), j, std::min(i + 1, N), j),
                                        slope(i, j, std::min(i + 1, N), j),
                                        slope(std::max(i - 1, 0), j, i, j));
                const float dy = either(slope(i, std::max(j - 1, 0), i, std::min(j + 1, N)),
                                        slope(i, j, i, std::min(j + 1, N)),
                                        slope(i, std::max(j - 1, 0), i, j));
                const QVector3D n = QVector3D(-dx, -dy, 1).normalized();
                const QVector3D c = std::isfinite(h) ? ramp((h + HEIGHT) / (2 * HEIGHT)) : QVector3D();
                g.vertices << -1 + step * i << -1 + step * j << (std::isfinite(h) ? h : 0.0f)
                           << n.x() << n.y() << n.z() << c.x() << c.y() << c.z();
            }
        }
        // Two triangles a cell, where the function is defined at all four corners: where it
        // isn't, there's a hole, not a spike.
        g.triangles.reserve(N * N * 6);
        for (int j = 0; j < N; ++j) {
            for (int i = 0; i < N; ++i) {
                if (!std::isfinite(height(i, j)) || !std::isfinite(height(i + 1, j))
                    || !std::isfinite(height(i, j + 1)) || !std::isfinite(height(i + 1, j + 1)))
                    continue;
                const quint32 a = j * (N + 1) + i, b = a + 1, c = a + N + 1, d = c + 1;
                g.triangles << a << b << d << a << d << c;
            }
        }
    }
    // The box's edges and a floor grid: unlit lines (no normal).
    auto line = [&](QVector3D p, QVector3D q, QVector3D colour) {
        for (const QVector3D &v : {p, q}) {
            g.lines << quint32(g.vertices.size() / kStride);
            g.vertices << v.x() << v.y() << v.z() << 0 << 0 << 0 << colour.x() << colour.y() << colour.z();
        }
    };
    const QVector3D edge(70 / 255.0f, 80 / 255.0f, 100 / 255.0f), grid(32 / 255.0f, 38 / 255.0f, 50 / 255.0f);
    const float H = HEIGHT;
    for (int k = 1; k < 8; ++k) {
        const float s = -1 + k * 0.25f;
        line({s, -1, -H}, {s, 1, -H}, grid);
        line({-1, s, -H}, {1, s, -H}, grid);
    }
    const float xs[2] = {-1, 1};
    for (float a : xs) {
        for (float b : xs) {
            line({a, b, -H}, {a, b, H}, edge); // posts
            line({-1, a, b * H}, {1, a, b * H}, edge);
            line({a, -1, b * H}, {a, 1, b * H}, edge);
        }
    }
    m_geometry = std::move(g);
    m_info = e ? QStringLiteral("x, y: −%1 … %1    z: %2 … %3")
                     .arg(formatNumber(m_range), formatNumber(std::round(lo * 1000) / 1000),
                          formatNumber(std::round(hi * 1000) / 1000))
               : QString();
    emit functionChanged();
    update();
}

QMatrix4x4 SurfaceView::viewProjection(const QSize &pixels) const
{
    const float aspect = pixels.height() > 0 ? float(pixels.width()) / pixels.height() : 1.0f;
    QMatrix4x4 projection;
    projection.perspective(32.0f, aspect, 0.1f, 100.0f);
    // Far enough for the box to fit the narrower side.
    const float distance = 5.8f * std::max(1.0f, 1.1f / aspect) / m_zoom;
    const QVector3D eye(distance * std::cos(m_pitch) * std::sin(m_yaw),
                        -distance * std::cos(m_pitch) * std::cos(m_yaw), distance * std::sin(m_pitch));
    QMatrix4x4 view;
    view.translate(float(m_pan.x()), float(m_pan.y()), 0);
    view.lookAt(eye, QVector3D(0, 0, -0.05f), QVector3D(0, 0, 1));
    return projection * view;
}

void SurfaceView::cameraMoved()
{
    const QMatrix4x4 m = viewProjection(size().toSize());
    auto at = [&](QVector3D p) {
        const QVector3D ndc = m.map(p);
        return QPointF((ndc.x() + 1) / 2 * width(), (1 - ndc.y()) / 2 * height());
    };
    // x and y by the floor's nearer edges, z above the leftmost post.
    const QMatrix4x4 &vp = m;
    auto depth = [&](QVector3D p) { return vp.map(p).z(); };
    const float H = HEIGHT;
    auto nearer = [&](QVector3D a, QVector3D b) { return depth(a) < depth(b) ? a : b; };
    m_labels[0] = at(nearer({0, -1.18f, -H}, {0, 1.18f, -H}));
    m_labels[1] = at(nearer({-1.18f, 0, -H}, {1.18f, 0, -H}));
    QPointF post = at({-1, -1, H + 0.14f});
    for (QVector3D c : {QVector3D(1, -1, H + 0.14f), QVector3D(1, 1, H + 0.14f), QVector3D(-1, 1, H + 0.14f)}) {
        const QPointF s = at(c);
        if (s.x() < post.x())
            post = s;
    }
    m_labels[2] = post;
    emit cameraChanged();
    update();
}

void SurfaceView::resetView()
{
    m_yaw = -0.75f;
    m_pitch = 0.55f;
    m_zoom = 1.0f;
    m_pan = {};
    cameraMoved();
}

void SurfaceView::zoomBy(qreal factor)
{
    m_zoom = std::clamp(float(m_zoom * factor), 0.4f, 4.0f);
    cameraMoved();
}

void SurfaceView::turnBy(qreal dx, qreal dy)
{
    m_yaw -= float(dx) * 0.008f;
    m_pitch = std::clamp(m_pitch + float(dy) * 0.008f, -1.45f, 1.45f);
    cameraMoved();
}

void SurfaceView::slideBy(qreal dx, qreal dy)
{
    // A pixel's worth of view units at the box's distance.
    const float unit = 2.0f / float(std::max(1.0, std::min(width(), height()))) * 1.6f / m_zoom;
    m_pan += QPointF(dx * unit, -dy * unit);
    cameraMoved();
}

void SurfaceView::mousePressEvent(QMouseEvent *event)
{
    m_last = event->position();
    m_sliding = event->button() != Qt::LeftButton || (event->modifiers() & Qt::ShiftModifier);
    event->accept();
}

void SurfaceView::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF d = event->position() - m_last;
    m_last = event->position();
    if (m_sliding)
        slideBy(d.x(), d.y());
    else
        turnBy(d.x(), d.y());
}

void SurfaceView::mouseDoubleClickEvent(QMouseEvent *)
{
    resetView();
}

void SurfaceView::wheelEvent(QWheelEvent *event)
{
    const double delta = event->angleDelta().y() != 0 ? event->angleDelta().y() / 8.0
                                                      : event->pixelDelta().y();
    zoomBy(std::pow(1.0015, delta * 4));
    event->accept();
}

void SurfaceView::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickRhiItem::geometryChange(newGeometry, oldGeometry);
    cameraMoved();
}
