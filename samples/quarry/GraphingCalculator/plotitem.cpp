#include "plotitem.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace {

// Curve colours, as the dots by the function fields.
const QColor kCurveColors[3] = {QColor(0x4c, 0x8d, 0xff), QColor(0xff, 0x9f, 0x43),
                                QColor(0x2e, 0xd4, 0x7a)};
const QColor kLabelColor(0x7f, 0x8a, 0xa0);

std::u32string toU32(const QString &text)
{
    const QList<uint> ucs4 = text.toUcs4();
    return std::u32string(reinterpret_cast<const char32_t *>(ucs4.constData()), size_t(ucs4.size()));
}

// A tidy grid step (1, 2 or 5 × 10ⁿ) at least `min` units apart.
double niceStep(double min)
{
    const double p = std::pow(10.0, std::floor(std::log10(min)));
    for (double m : {1.0, 2.0, 5.0, 10.0}) {
        if (m * p >= min)
            return m * p;
    }
    return 10 * p;
}

// A tick value without float noise: 0.30000000000000004 → 0.3.
QString tickText(double v, double step)
{
    const int decimals = int(std::max(0.0, -std::floor(std::log10(step))));
    QString s = QString::number(v, 'f', decimals);
    bool allZero = true;
    for (QChar c : s) {
        if (c != '-' && c != '0' && c != '.')
            allZero = false;
    }
    if (allZero)
        return QStringLiteral("0");
    return s.replace('-', QChar(0x2212));
}

QPen pen(const QColor &color, qreal width)
{
    QPen p(color, width);
    p.setCapStyle(Qt::RoundCap);
    p.setJoinStyle(Qt::RoundJoin);
    return p;
}

// Height → colour, from deep indigo through magenta to warm yellow.
std::array<double, 3> ramp(double t)
{
    static const double stops[5][3] = {
        {40, 30, 120}, {110, 50, 190}, {210, 70, 150}, {250, 140, 80}, {250, 225, 110}};
    t = std::clamp(t, 0.0, 1.0) * 4;
    const int i = std::min(int(std::floor(t)), 3);
    const double f = t - i;
    std::array<double, 3> c;
    for (int k = 0; k < 3; ++k)
        c[k] = stops[i][k] + (stops[i + 1][k] - stops[i][k]) * f;
    return c;
}

QColor rgb(double r, double g, double b, int a = 255)
{
    return QColor(int(std::clamp(r, 0.0, 255.0)), int(std::clamp(g, 0.0, 255.0)),
                  int(std::clamp(b, 0.0, 255.0)), a);
}

using P3 = std::array<double, 3>;

P3 sub(const P3 &a, const P3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
P3 cross(const P3 &a, const P3 &b)
{
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
P3 normalize(const P3 &a)
{
    const double l = std::max(std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), 1e-12);
    return {a[0] / l, a[1] / l, a[2] / l};
}

struct Projected
{
    QPointF pt;
    double depth; // bigger is farther
};

struct Camera
{
    double sinYaw, cosYaw, sinPitch, cosPitch, cx, cy, size;

    Projected project(const P3 &p) const
    {
        const double x = p[0] * cosYaw - p[1] * sinYaw;
        const double y = p[0] * sinYaw + p[1] * cosYaw;
        const double up = y * sinPitch + p[2] * cosPitch;
        const double depth = y * cosPitch - p[2] * sinPitch;
        const double f = 5.0 / (5.0 + depth);
        return {QPointF(cx + x * f * size, cy - up * f * size), depth};
    }
};

QString formatNumber(double v)
{
    return QString::fromStdString(expr::format(v));
}

} // namespace

PlotItem::PlotItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    m_text[0] = QStringLiteral("sin(x)");
    m_text[1] = QStringLiteral("x^2/4 - 2");
    m_text[3] = QStringLiteral("sin(sqrt(x^2 + y^2))");
    for (int i = 0; i < 4; ++i)
        setFunction(i, m_text[i]);
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptHoverEvents(true);
    connect(this, &QQuickItem::widthChanged, this, [this] { update(); });
    connect(this, &QQuickItem::heightChanged, this, [this] { update(); });
}

void PlotItem::setMode(int mode)
{
    if (mode == m_mode)
        return;
    m_mode = mode;
    emit modeChanged();
    update();
}

void PlotItem::setFunction(int index, const QString &text)
{
    m_text[index] = text;
    m_expr[index].reset();
    m_error[index] = false;
    if (!text.trimmed().isEmpty()) {
        expr::Parsed p = expr::parse(toU32(text.trimmed()));
        if (p.ok)
            m_expr[index] = std::move(p.node);
        else
            m_error[index] = true;
    }
    emit functionsChanged();
    update();
}

QVariantList PlotItem::errors() const
{
    return {m_error[0], m_error[1], m_error[2], m_error[3]};
}

void PlotItem::resetView()
{
    m_view2d = {};
    m_view3d = {};
    update();
}

void PlotItem::zoomAt(qreal factor, qreal sx, qreal sy)
{
    if (m_mode == 0) {
        // Keep the plane point under (sx, sy) where it is.
        const double w = width(), h = height();
        auto toPlane = [&](double px, double py) {
            return QPointF(m_view2d.cx + (px - w / 2) / m_view2d.scale,
                           m_view2d.cy - (py - h / 2) / m_view2d.scale);
        };
        const QPointF before = toPlane(sx, sy);
        m_view2d.scale = std::clamp(m_view2d.scale * factor, 0.5, 50000.0);
        const QPointF after = toPlane(sx, sy);
        m_view2d.cx += before.x() - after.x();
        m_view2d.cy += before.y() - after.y();
    } else {
        m_view3d.zoom = std::clamp(m_view3d.zoom * factor, 0.4, 3.0);
    }
    update();
}

void PlotItem::mousePressEvent(QMouseEvent *event)
{
    m_last = event->position();
    event->accept();
}

void PlotItem::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF d = event->position() - m_last;
    m_last = event->position();
    if (m_mode == 0) {
        m_view2d.cx -= d.x() / m_view2d.scale;
        m_view2d.cy += d.y() / m_view2d.scale;
    } else {
        m_view3d.yaw += d.x() * 0.01;
        m_view3d.pitch = std::clamp(m_view3d.pitch + d.y() * 0.01, 0.05, 1.5);
    }
    update();
}

void PlotItem::mouseDoubleClickEvent(QMouseEvent *)
{
    resetView();
}

void PlotItem::wheelEvent(QWheelEvent *event)
{
    const double delta = event->angleDelta().y() != 0 ? event->angleDelta().y() / 8.0
                                                      : event->pixelDelta().y();
    zoomAt(std::pow(1.0015, delta * 4), event->position().x(), event->position().y());
    event->accept();
}

void PlotItem::hoverMoveEvent(QHoverEvent *event)
{
    m_last = event->position();
}

void PlotItem::paint(QPainter *painter)
{
    if (width() < 2 || height() < 2)
        return;
    painter->setRenderHint(QPainter::Antialiasing);
    QFont font = painter->font();
    font.setPixelSize(11);
    painter->setFont(font);
    if (m_mode == 0)
        paint2D(painter);
    else
        paint3D(painter);
}

void PlotItem::paint2D(QPainter *p)
{
    const double w = width(), h = height();
    const View2D v = m_view2d;
    auto toScreen = [&](double x, double y) {
        return QPointF(w / 2 + (x - v.cx) * v.scale, h / 2 - (y - v.cy) * v.scale);
    };
    auto toPlane = [&](double sx, double sy) {
        return QPointF(v.cx + (sx - w / 2) / v.scale, v.cy - (sy - h / 2) / v.scale);
    };

    // Grid: minor lines every step, major every 5, at least ~18 points apart.
    const double step = niceStep(18.0 / v.scale);
    const double major = niceStep(80.0 / v.scale);
    const QPointF topLeft = toPlane(0, 0), bottomRight = toPlane(w, h);
    const double x0 = topLeft.x(), y1 = topLeft.y(), x1 = bottomRight.x(), y0 = bottomRight.y();
    QPainterPath minorPath, majorPath;
    auto isMajor = [&](double t) { return std::fabs(std::round(t / major) * major - t) < step * 0.01; };
    for (long long k = (long long)std::floor(x0 / step); k * step <= x1; ++k) {
        const double x = k * step;
        const double sx = toScreen(x, 0).x();
        QPainterPath &path = isMajor(x) ? majorPath : minorPath;
        path.moveTo(sx, 0);
        path.lineTo(sx, h);
    }
    for (long long k = (long long)std::floor(y0 / step); k * step <= y1; ++k) {
        const double y = k * step;
        const double sy = toScreen(0, y).y();
        QPainterPath &path = isMajor(y) ? majorPath : minorPath;
        path.moveTo(0, sy);
        path.lineTo(w, sy);
    }
    p->strokePath(minorPath, pen(QColor(255, 255, 255, 10), 1));
    p->strokePath(majorPath, pen(QColor(255, 255, 255, 24), 1));

    // Axes, and the labels along them (kept on screen when an axis isn't).
    const QPointF origin = toScreen(0, 0);
    QPainterPath axes;
    axes.moveTo(origin.x(), 0);
    axes.lineTo(origin.x(), h);
    axes.moveTo(0, origin.y());
    axes.lineTo(w, origin.y());
    p->strokePath(axes, pen(QColor(170, 180, 200, 110), 1.5));
    p->setPen(kLabelColor);
    const QFontMetricsF fm(p->font());
    const double labelY = std::clamp(origin.y(), 4.0, h - 18.0);
    for (long long k = (long long)std::floor(x0 / major); k * major <= x1; ++k) {
        const double x = k * major;
        const double sx = toScreen(x, 0).x();
        if (std::fabs(x) > major * 0.01 && sx > 14 && sx < w - 24)
            p->drawText(QPointF(sx + 4, labelY + 2 + fm.ascent()), tickText(x, major));
    }
    const double labelX = std::clamp(origin.x() + 5, 4.0, w - 40);
    for (long long k = (long long)std::floor(y0 / major); k * major <= y1; ++k) {
        const double y = k * major;
        const double sy = toScreen(0, y).y();
        if (std::fabs(y) > major * 0.01 && sy > 10 && sy < h - 20)
            p->drawText(QPointF(labelX, sy - 16 + fm.ascent()), tickText(y, major));
    }

    // The curves: one sample per half point; a gap where the function isn't defined or
    // jumps (tan's asymptotes).
    for (int f = 0; f < 3; ++f) {
        if (!m_expr[f])
            continue;
        QPainterPath path;
        bool haveLast = false;
        double lastY = 0;
        const int samples = int(w * 2);
        for (int i = 0; i <= samples; ++i) {
            const double sx = i / 2.0;
            expr::Env env;
            env.x = toPlane(sx, 0).x();
            const double y = m_expr[f]->eval(env);
            const double sy = toScreen(0, y).y();
            if (!std::isfinite(y) || sy < -10 * h || sy > 11 * h) {
                haveLast = false;
                continue;
            }
            if (haveLast && std::fabs(sy - lastY) < h * 0.9)
                path.lineTo(sx, sy);
            else
                path.moveTo(sx, sy);
            haveLast = true;
            lastY = sy;
        }
        // A soft glow under a crisp line.
        QColor glow = kCurveColors[f];
        glow.setAlpha(40);
        p->strokePath(path, pen(glow, 7));
        p->strokePath(path, pen(kCurveColors[f], 2.4));
    }
}

void PlotItem::paint3D(QPainter *p)
{
    const double w = width(), h = height();
    if (!m_expr[3])
        return;
    const expr::Node &e = *m_expr[3];
    const View3D v = m_view3d;
    constexpr int N = 48;          // grid cells per side
    constexpr double HEIGHT = 0.75; // half the box's height (its width is 2)
    const Camera cam{std::sin(v.yaw), std::cos(v.yaw), std::sin(v.pitch), std::cos(v.pitch),
                     w / 2, h / 2 + h * 0.04, std::min(w * 0.3, h * 0.36) * v.zoom};

    // Sample the surface, and find its height range.
    const double r = v.range;
    std::vector<double> z((N + 1) * (N + 1));
    double lo = std::numeric_limits<double>::infinity(), hi = -lo;
    for (int j = 0; j <= N; ++j) {
        for (int i = 0; i <= N; ++i) {
            expr::Env env;
            env.x = -r + 2 * r * i / N;
            env.y = -r + 2 * r * j / N;
            const double val = e.eval(env);
            if (std::isfinite(val)) {
                lo = std::min(lo, val);
                hi = std::max(hi, val);
            }
            z[j * (N + 1) + i] = val;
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
    auto world = [&](int i, int j, P3 &out) {
        const double val = z[j * (N + 1) + i];
        if (!std::isfinite(val))
            return false;
        out = {-1.0 + 2.0 * i / N, -1.0 + 2.0 * j / N, -HEIGHT + 2 * HEIGHT * (val - lo) / (hi - lo)};
        return true;
    };

    // The floor grid and the box, behind everything.
    QPainterPath floor;
    for (int k = 0; k <= 8; ++k) {
        const double s = -1.0 + k * 0.25;
        const P3 segs[2][2] = {{{s, -1, -HEIGHT}, {s, 1, -HEIGHT}}, {{-1, s, -HEIGHT}, {1, s, -HEIGHT}}};
        for (const auto &seg : segs) {
            floor.moveTo(cam.project(seg[0]).pt);
            floor.lineTo(cam.project(seg[1]).pt);
        }
    }
    p->strokePath(floor, QPen(QColor(255, 255, 255, 22), 1));
    QPainterPath posts;
    for (auto [x, y] : {std::pair{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}}) {
        posts.moveTo(cam.project({x, y, -HEIGHT}).pt);
        posts.lineTo(cam.project({x, y, HEIGHT}).pt);
    }
    p->strokePath(posts, QPen(QColor(255, 255, 255, 14), 1));

    // The quads, far to near.
    struct Quad
    {
        double depth;
        QPolygonF poly;
        double height, lit;
    };
    const P3 light = normalize({-0.45, -0.35, 0.82});
    std::vector<Quad> quads;
    quads.reserve(N * N);
    for (int j = 0; j < N; ++j) {
        for (int i = 0; i < N; ++i) {
            P3 a, b, c, d;
            if (!world(i, j, a) || !world(i + 1, j, b) || !world(i + 1, j + 1, c) || !world(i, j + 1, d))
                continue;
            const Projected pa = cam.project(a), pb = cam.project(b), pc = cam.project(c),
                            pd = cam.project(d);
            const P3 n = normalize(cross(sub(c, a), sub(d, b)));
            const double lit = 0.35 + 0.65 * std::fabs(n[0] * light[0] + n[1] * light[1] + n[2] * light[2]);
            const double height = ((a[2] + b[2] + c[2] + d[2]) / 4 + HEIGHT) / (2 * HEIGHT);
            quads.push_back({(pa.depth + pb.depth + pc.depth + pd.depth) / 4,
                             QPolygonF({pa.pt, pb.pt, pc.pt, pd.pt}), height, lit});
        }
    }
    std::sort(quads.begin(), quads.end(), [](const Quad &x, const Quad &y) { return x.depth > y.depth; });
    for (const Quad &q : quads) {
        const auto c = ramp(q.height);
        p->setBrush(rgb(c[0] * q.lit, c[1] * q.lit, c[2] * q.lit));
        p->setPen(pen(rgb(c[0] * q.lit * 0.55, c[1] * q.lit * 0.55, c[2] * q.lit * 0.55, 160), 0.6));
        p->drawPolygon(q.poly);
    }

    // Axis names at the box's edges (x and y by the floor's nearer edges, z on the
    // leftmost post: never behind the surface), and the ranges.
    p->setPen(kLabelColor);
    const QFontMetricsF fm(p->font());
    auto label = [&](const P3 &pt, const QString &text) {
        const QPointF s = cam.project(pt).pt;
        p->drawText(QPointF(s.x() - 4, s.y() - 8 + fm.ascent()), text);
    };
    auto nearer = [&](const P3 &a, const P3 &b) { return cam.project(a).depth < cam.project(b).depth ? a : b; };
    label(nearer({0, -1.2, -HEIGHT}, {0, 1.2, -HEIGHT}), QStringLiteral("x"));
    label(nearer({-1.2, 0, -HEIGHT}, {1.2, 0, -HEIGHT}), QStringLiteral("y"));
    P3 post = {-1, -1, HEIGHT + 0.12};
    for (auto [x, y] : {std::pair{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}}) {
        const P3 cand = {x, y, HEIGHT + 0.12};
        if (cam.project(cand).pt.x() < cam.project(post).pt.x())
            post = cand;
    }
    label(post, QStringLiteral("z"));
    p->drawText(QPointF(14, h - 26 + fm.ascent()),
                QStringLiteral("x, y: −%1 … %1    z: %2 … %3")
                    .arg(formatNumber(r), formatNumber(std::round(lo * 1000) / 1000),
                         formatNumber(std::round(hi * 1000) / 1000)));
}
