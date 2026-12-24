#include "surface.h"

#include <QFile>
#include <QVector3D>
#include <rhi/qrhi.h> // QRhi: linked through Qt's private Gui module

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

namespace {

constexpr int kStride = 9; // floats per vertex: position, normal, color

// Height → color, from deep indigo through magenta to warm yellow (as the 2D graph's).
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

std::u32string toU32(const QString &text)
{
    const QList<uint> ucs4 = text.toUcs4();
    return std::u32string(reinterpret_cast<const char32_t *>(ucs4.constData()), size_t(ucs4.size()));
}

} // namespace

// --- Geometry ---

SurfaceGeometry SurfaceGeometry::build(const QString &function, double range)
{
    static int revision = 0;
    SurfaceGeometry g;
    g.revision = ++revision;
    std::optional<expr::Node> e;
    if (!function.trimmed().isEmpty()) {
        expr::Parsed p = expr::parse(toU32(function.trimmed()));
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
                env.x = -range + 2 * range * i / N;
                env.y = -range + 2 * range * j / N;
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
    auto line = [&](QVector3D p, QVector3D q, QVector3D color) {
        for (const QVector3D &v : {p, q}) {
            g.lines << quint32(g.vertices.size() / kStride);
            g.vertices << v.x() << v.y() << v.z() << 0 << 0 << 0 << color.x() << color.y() << color.z();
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
    if (e)
        g.info = QStringLiteral("x, y: −%1 … %1    z: %2 … %3")
                     .arg(formatNumber(range), formatNumber(std::round(lo * 1000) / 1000), formatNumber(std::round(hi * 1000) / 1000));
    return g;
}

// --- Camera ---

void SurfaceCamera::turn(double dx, double dy)
{
    m_yaw -= float(dx) * 0.008f;
    m_pitch = std::clamp(m_pitch + float(dy) * 0.008f, -1.45f, 1.45f);
}

void SurfaceCamera::slide(double dx, double dy, const QSizeF &size)
{
    // A pixel's worth of view units at the box's distance.
    const double unit = 3.2 / std::max(1.0, std::min(size.width(), size.height())) / m_zoom;
    m_pan += QPointF(dx * unit, -dy * unit);
}

void SurfaceCamera::zoom(double factor) { m_zoom = std::clamp(float(m_zoom * factor), 0.4f, 4.0f); }

QMatrix4x4 SurfaceCamera::view() const
{
    const float distance = 5.8f / m_zoom;
    const QVector3D eye(distance * std::cos(m_pitch) * std::sin(m_yaw), -distance * std::cos(m_pitch) * std::cos(m_yaw), distance * std::sin(m_pitch));
    QMatrix4x4 view;
    view.translate(float(m_pan.x()), float(m_pan.y()), 0);
    view.lookAt(eye, QVector3D(0, 0, -0.05f), QVector3D(0, 0, 1));
    return view;
}

QMatrix4x4 SurfaceCamera::projection(const QSizeF &size) const
{
    // Wide enough for the box to fit the narrower side.
    const float aspect = size.height() > 0 ? float(size.width() / size.height()) : 1.0f;
    const float half = std::tan(16.0f * float(M_PI) / 180) * std::max(1.0f, 1.1f / aspect);
    QMatrix4x4 projection;
    projection.perspective(2 * std::atan(half) * 180 / float(M_PI), aspect, 0.1f, 100.0f);
    return projection;
}

QList<QPointF> SurfaceCamera::axisNames(const QSizeF &size) const
{
    const QMatrix4x4 m = projection(size) * view();
    auto at = [&](const QVector3D &p) {
        const QVector3D ndc = m.map(p);
        return QPointF((ndc.x() + 1) / 2 * size.width(), (1 - ndc.y()) / 2 * size.height());
    };
    auto nearer = [&](const QVector3D &a, const QVector3D &b) { return m.map(a).z() < m.map(b).z() ? a : b; };
    // x and y by the floor's nearer edges, z above the leftmost post.
    const float H = SurfaceGeometry::HEIGHT, up = H + 0.14f;
    QPointF post = at({-1, -1, up});
    for (const QVector3D &c : {QVector3D(1, -1, up), QVector3D(1, 1, up), QVector3D(-1, 1, up)})
        if (at(c).x() < post.x())
            post = at(c);
    return {at(nearer({0, -1.18f, -H}, {0, 1.18f, -H})), at(nearer({-1.18f, 0, -H}, {1.18f, 0, -H})), post};
}

// --- Drawing ---

SurfacePainter::SurfacePainter() = default;
SurfacePainter::~SurfacePainter() = default;

void SurfacePainter::initialize(QRhi *rhi, QRhiRenderTarget *target)
{
    if (m_rhi != rhi) { // another window, or its graphics were lost
        m_pipelines.clear();
        m_bindings.reset();
        m_vertices.reset();
        m_triangles.reset();
        m_lines.reset();
        m_uniforms.reset();
        m_uploaded = -1;
        m_rhi = rhi;
    }
    if (!m_uniforms) {
        m_uniforms.reset(m_rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 128));
        m_uniforms->create();
        m_bindings.reset(m_rhi->newShaderResourceBindings());
        m_bindings->setBindings({QRhiShaderResourceBinding::uniformBuffer(0, QRhiShaderResourceBinding::VertexStage | QRhiShaderResourceBinding::FragmentStage, m_uniforms.get())});
        m_bindings->create();
    }
    const int samples = target->sampleCount();
    if (m_pipelines.count(samples))
        return;
    Pipelines &made = m_pipelines[samples];
    made.pass.reset(target->renderPassDescriptor()->newCompatibleRenderPassDescriptor());
    const QShader vs = loadShader(QStringLiteral(":/shaders/surface.vert.qsb")), fs = loadShader(QStringLiteral(":/shaders/surface.frag.qsb"));
    QRhiVertexInputLayout layout;
    layout.setBindings({{kStride * sizeof(float)}});
    layout.setAttributes({{0, 0, QRhiVertexInputAttribute::Float3, 0},
                          {0, 1, QRhiVertexInputAttribute::Float3, 3 * sizeof(float)},
                          {0, 2, QRhiVertexInputAttribute::Float3, 6 * sizeof(float)}});
    auto make = [&](QRhiGraphicsPipeline::Topology topology) {
        std::unique_ptr<QRhiGraphicsPipeline> p(m_rhi->newGraphicsPipeline());
        p->setTopology(topology);
        p->setDepthTest(true);
        p->setDepthWrite(true);
        p->setDepthOp(QRhiGraphicsPipeline::LessOrEqual);
        p->setCullMode(QRhiGraphicsPipeline::None);
        p->setSampleCount(samples);
        p->setShaderStages({{QRhiShaderStage::Vertex, vs}, {QRhiShaderStage::Fragment, fs}});
        p->setVertexInputLayout(layout);
        p->setShaderResourceBindings(m_bindings.get());
        p->setRenderPassDescriptor(made.pass.get());
        p->create();
        return p;
    };
    made.triangles = make(QRhiGraphicsPipeline::Triangles);
    made.lines = make(QRhiGraphicsPipeline::Lines);
}

void SurfacePainter::paint(QRhiCommandBuffer *cb, QRhiRenderTarget *target, const SurfaceGeometry &geometry, const SurfaceCamera &camera)
{
    QRhiResourceUpdateBatch *u = m_rhi->nextResourceUpdateBatch();
    if (m_uploaded != geometry.revision) { // only when the function changed: turning sends the camera alone
        m_uploaded = geometry.revision;
        m_triangleCount = int(geometry.triangles.size());
        m_lineCount = int(geometry.lines.size());
        auto upload = [&](std::unique_ptr<QRhiBuffer> &buffer, QRhiBuffer::UsageFlags usage, const void *data, qsizetype bytes) {
            if (bytes == 0)
                return;
            if (!buffer || buffer->size() < bytes) {
                buffer.reset(m_rhi->newBuffer(QRhiBuffer::Immutable, usage, quint32(bytes)));
                buffer->create();
            }
            u->uploadStaticBuffer(buffer.get(), 0, quint32(bytes), data);
        };
        upload(m_vertices, QRhiBuffer::VertexBuffer, geometry.vertices.constData(), geometry.vertices.size() * qsizetype(sizeof(float)));
        upload(m_triangles, QRhiBuffer::IndexBuffer, geometry.triangles.constData(), geometry.triangles.size() * qsizetype(sizeof(quint32)));
        upload(m_lines, QRhiBuffer::IndexBuffer, geometry.lines.constData(), geometry.lines.size() * qsizetype(sizeof(quint32)));
    }
    const QSize size = target->pixelSize();
    const QMatrix4x4 view = camera.view(), mvp = m_rhi->clipSpaceCorrMatrix() * camera.projection(size) * view;
    u->updateDynamicBuffer(m_uniforms.get(), 0, 64, mvp.constData());
    u->updateDynamicBuffer(m_uniforms.get(), 64, 64, view.constData());

    cb->beginPass(target, QColor(0, 0, 0, 0), {1.0f, 0}, u); // transparent: what's behind it shows
    const Pipelines &pipelines = m_pipelines.at(target->sampleCount());
    auto draw = [&](QRhiGraphicsPipeline *pipeline, QRhiBuffer *indexes, int count) {
        if (!m_vertices || !count)
            return;
        const QRhiCommandBuffer::VertexInput input(m_vertices.get(), 0);
        cb->setGraphicsPipeline(pipeline);
        cb->setViewport({0, 0, float(size.width()), float(size.height())});
        cb->setShaderResources();
        cb->setVertexInput(0, 1, &input, indexes, 0, QRhiCommandBuffer::IndexUInt32);
        cb->drawIndexed(quint32(count));
    };
    draw(pipelines.triangles.get(), m_triangles.get(), m_triangleCount);
    draw(pipelines.lines.get(), m_lines.get(), m_lineCount);
    cb->endPass();
}
