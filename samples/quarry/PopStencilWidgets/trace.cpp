#include "trace.h"

#include <QHash>
#include <QPointF>

#include <algorithm>
#include <cmath>

namespace Trace {

QPainterPath Layer::path() const
{
    QPainterPath p;
    p.setFillRule(Qt::OddEvenFill);
    for (const Shape &s : shapes)
        p.addPath(s.path);
    return p;
}

namespace {

// 4-connected pieces: a label per pixel (-1 outside), and each piece's size.
std::vector<int> label(const std::vector<uchar> &on, int w, int h, std::vector<int> &sizes)
{
    std::vector<int> lab(on.size(), -1), stack;
    for (size_t start = 0; start < on.size(); ++start) {
        if (!on[start] || lab[start] >= 0)
            continue;
        const int id = int(sizes.size());
        int n = 0;
        stack.push_back(int(start));
        lab[start] = id;
        while (!stack.empty()) {
            const int i = stack.back();
            stack.pop_back();
            ++n;
            const int x = i % w, y = i / w;
            const int next[4] = {x > 0 ? i - 1 : -1, x < w - 1 ? i + 1 : -1, y > 0 ? i - w : -1, y < h - 1 ? i + w : -1};
            for (int j : next)
                if (j >= 0 && on[j] && lab[j] < 0) {
                    lab[j] = id;
                    stack.push_back(j);
                }
        }
        sizes.push_back(n);
    }
    return lab;
}

double distanceToSegment(QPointF p, QPointF a, QPointF b)
{
    const QPointF d = b - a;
    const double len2 = QPointF::dotProduct(d, d);
    if (len2 == 0)
        return std::hypot(p.x() - a.x(), p.y() - a.y());
    const double t = std::clamp(QPointF::dotProduct(p - a, d) / len2, 0.0, 1.0);
    const QPointF q = a + t * d;
    return std::hypot(p.x() - q.x(), p.y() - q.y());
}

// Douglas–Peucker: the fewest points within the tolerance.
void simplify(const QList<QPointF> &pts, int a, int b, double tol, QList<QPointF> &out)
{
    double worst = 0;
    int at = -1;
    for (int i = a + 1; i < b; ++i) {
        const double d = distanceToSegment(pts[i], pts[a], pts[b]);
        if (d > worst) { worst = d; at = i; }
    }
    if (at >= 0 && worst > tol) {
        simplify(pts, a, at, tol, out);
        simplify(pts, at, b, tol, out);
    } else {
        out << pts[b];
    }
}

QString num(double v)
{
    QString s = QString::number(v, 'f', 1);
    if (s.endsWith(QLatin1String(".0")))
        s.chop(2);
    return s;
}

// A closed outline, smoothed: curves through the middle of each side, except at corners.
void addLoop(const QList<QPointF> &corners, const Options &o, QPainterPath &path, QString &svg)
{
    // Simplify between the first point and the one farthest from it.
    int far = 0;
    double best = -1;
    for (int i = 1; i < corners.size(); ++i) {
        const QPointF d = corners[i] - corners[0];
        if (QPointF::dotProduct(d, d) > best) { best = QPointF::dotProduct(d, d); far = i; }
    }
    QList<QPointF> ring = corners;
    ring << corners[0];
    QList<QPointF> p{ring[0]};
    simplify(ring, 0, far, o.tolerance, p);
    simplify(ring, far, int(ring.size()) - 1, o.tolerance, p);
    p.removeLast(); // the start again
    const int n = int(p.size());
    if (n < 3)
        return;
    auto mid = [&](int i) { return (p[i % n] + p[(i + 1) % n]) / 2; };
    const double cosCorner = std::cos(o.corner * M_PI / 180);
    const QPointF start = mid(n - 1);
    path.moveTo(start);
    svg += QStringLiteral("M%1 %2").arg(num(start.x()), num(start.y()));
    for (int i = 0; i < n; ++i) {
        const QPointF a = p[(i + n - 1) % n], v = p[i], b = p[(i + 1) % n];
        const QPointF d1 = v - a, d2 = b - v;
        const double l = std::hypot(d1.x(), d1.y()) * std::hypot(d2.x(), d2.y());
        const bool corner = l > 0 && QPointF::dotProduct(d1, d2) / l < cosCorner;
        const QPointF m = mid(i);
        if (corner) {
            path.lineTo(v);
            path.lineTo(m);
            svg += QStringLiteral("L%1 %2L%3 %4").arg(num(v.x()), num(v.y()), num(m.x()), num(m.y()));
        } else {
            path.quadTo(v, m);
            svg += QStringLiteral("Q%1 %2 %3 %4").arg(num(v.x()), num(v.y()), num(m.x()), num(m.y()));
        }
    }
    path.closeSubpath();
    svg += QLatin1Char('Z');
}

} // namespace

QList<Layer> trace(const Pop::Levels &lv, const Options &o)
{
    const int w = lv.width, h = lv.height, vw = w + 1;
    // Directions: east, south, west, north (y down).
    static const int dx[4] = {1, 0, -1, 0}, dy[4] = {0, 1, 0, -1};
    QList<Layer> layers;
    for (int k = lv.tones; k >= 1; --k) {
        std::vector<uchar> on(lv.data.size());
        for (size_t i = 0; i < on.size(); ++i)
            on[i] = lv.data[i] >= 1 && lv.data[i] <= k;
        std::vector<int> sizes;
        std::vector<int> lab = label(on, w, h, sizes);
        for (size_t i = 0; i < on.size(); ++i)
            if (on[i] && sizes[lab[i]] < o.speckle) { on[i] = 0; lab[i] = -1; }
        auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && on[size_t(y) * w + x]; };
        // The outline's edges, each from a corner of the pixel grid, with the piece on its left.
        std::vector<uchar> out(size_t(vw) * (h + 1));
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                if (!in(x, y)) continue;
                if (!in(x, y - 1)) out[size_t(y) * vw + x + 1] |= 1 << 2;   // top: west
                if (!in(x - 1, y)) out[size_t(y) * vw + x] |= 1 << 1;       // left: south
                if (!in(x, y + 1)) out[size_t(y + 1) * vw + x] |= 1 << 0;   // bottom: east
                if (!in(x + 1, y)) out[size_t(y + 1) * vw + x + 1] |= 1 << 3; // right: north
            }
        // Follow them into loops, keeping to the same piece where two touch at a corner.
        QHash<int, Shape> shapes;
        QList<int> order;
        for (size_t v0 = 0; v0 < out.size(); ++v0) {
            while (out[v0]) {
                int d = 0;
                while (!(out[v0] >> d & 1)) ++d;
                int x = int(v0 % vw), y = int(v0 / vw);
                // The pixel on this first edge's left: which piece the loop belongs to.
                const int px = d == 0 ? x : d == 1 ? x : d == 2 ? x - 1 : x - 1;
                const int py = d == 0 ? y - 1 : d == 1 ? y : d == 2 ? y : y - 1;
                const int piece = lab[size_t(py) * w + px];
                QList<QPointF> corners;
                double area = 0;
                int prev = -1;
                const int sx = x, sy = y;
                for (;;) {
                    const size_t v = size_t(y) * vw + x;
                    if (!out[v] || (prev >= 0 && x == sx && y == sy)) break;
                    int nd = -1;
                    const int pref[3] = {prev < 0 ? d : (prev + 3) % 4, prev < 0 ? d : prev, prev < 0 ? d : (prev + 1) % 4};
                    for (int c : pref)
                        if (out[v] >> c & 1) { nd = c; break; }
                    if (nd < 0) break;
                    out[v] &= uchar(~(1 << nd));
                    if (nd != prev)
                        corners << QPointF(x, y);
                    const int nx = x + dx[nd], ny = y + dy[nd];
                    area += double(x) * ny - double(nx) * y;
                    x = nx; y = ny; prev = nd;
                }
                if (corners.size() < 4 || std::abs(area) / 2 < o.speckle || piece < 0)
                    continue;
                if (!shapes.contains(piece)) {
                    order << piece;
                    shapes[piece].path.setFillRule(Qt::OddEvenFill);
                }
                Shape &s = shapes[piece];
                addLoop(corners, o, s.path, s.svg);
            }
        }
        Layer layer;
        layer.tone = k;
        for (int piece : std::as_const(order))
            if (!shapes[piece].svg.isEmpty())
                layer.shapes << shapes[piece];
        layers << layer;
    }
    return layers;
}

namespace {

QString hex(const QColor &c) { return c.name(QColor::HexRgb); }

void group(QString &s, const Pop::Levels &lv, const Pop::Palette &p, const QList<Layer> &layers, int ax, int ay, bool background)
{
    const QList<QColor> colors = Pop::toneColors(p, lv.tones);
    s += QStringLiteral("  <g transform=\"translate(%1,%2)\">\n").arg(ax).arg(ay);
    if (background)
        s += QStringLiteral("    <rect width=\"%1\" height=\"%2\" fill=\"%3\"/>\n").arg(lv.width).arg(lv.height).arg(hex(QColor(p.background)));
    for (const Layer &l : layers) {
        s += QStringLiteral("    <g id=\"tone-%1\" fill=\"%2\" fill-rule=\"evenodd\">").arg(l.tone).arg(hex(colors[l.tone - 1]));
        for (const Shape &sh : l.shapes)
            s += QStringLiteral("<path d=\"%1\"/>").arg(sh.svg);
        s += QStringLiteral("</g>\n");
    }
    s += QStringLiteral("  </g>\n");
}

QString open(int w, int h)
{
    return QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %1 %2\" width=\"%1\" height=\"%2\">\n").arg(w).arg(h);
}

} // namespace

QString picture(const Pop::Levels &lv, const Pop::Palette &p, const QList<Layer> &layers, bool background)
{
    QString s = open(lv.width, lv.height);
    group(s, lv, p, layers, 0, 0, background);
    return s + QStringLiteral("</svg>\n");
}

QString grid(const Pop::Levels &lv, const Pop::Palette *palettes[4], const QList<Layer> &layers)
{
    QString s = open(lv.width * 2, lv.height * 2);
    for (int i = 0; i < 4; ++i)
        group(s, lv, *palettes[i], layers, i % 2 * lv.width, i / 2 * lv.height, true);
    return s + QStringLiteral("</svg>\n");
}

QString stencil(const Pop::Levels &lv, const Layer &layer, const QColor &color, int index, int count)
{
    const double w = lv.width, h = lv.height, m = 18, vw = w + m * 4, vh = h + m * 4;
    QString s = QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"%1 %1 %2 %3\" width=\"%2\" height=\"%3\">\n")
                    .arg(num(-m * 2), num(vw), num(vh));
    s += QStringLiteral("  <!-- Stencil %1 of %2: spray %3 -->\n").arg(index + 1).arg(count).arg(hex(color));
    s += QStringLiteral("  <g fill=\"#000000\" fill-rule=\"evenodd\">");
    for (const Shape &sh : layer.shapes)
        s += QStringLiteral("<path d=\"%1\"/>").arg(sh.svg);
    s += QStringLiteral("</g>\n  <g stroke=\"#000000\" stroke-width=\"1.5\" fill=\"none\">");
    const QPointF marks[4] = {{-m, -m}, {w + m, -m}, {-m, h + m}, {w + m, h + m}};
    for (QPointF c : marks)
        s += QStringLiteral("<circle cx=\"%1\" cy=\"%2\" r=\"6\"/><path d=\"M %3 %2 H %4 M %1 %5 V %6\"/>")
                 .arg(num(c.x()), num(c.y()), num(c.x() - 10), num(c.x() + 10), num(c.y() - 10), num(c.y() + 10));
    return s + QStringLiteral("</g>\n</svg>\n");
}

} // namespace Trace
