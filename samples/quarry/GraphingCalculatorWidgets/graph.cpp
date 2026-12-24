#include "graph.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace {

// Curve colors, as the dots by the function fields.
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

} // namespace

void Graph::setFunction(int index, const QString &text)
{
    m_text[index] = text;
    m_expr[index].reset();
    m_error[index] = false;
    if (text.trimmed().isEmpty())
        return;
    expr::Parsed p = expr::parse(toU32(text.trimmed()));
    if (p.ok)
        m_expr[index] = std::move(p.node);
    else
        m_error[index] = true;
}

void Graph::resetView()
{
    m_cx = m_cy = 0;
    m_scale = 60;
}

void Graph::pan(const QPointF &pixels)
{
    m_cx -= pixels.x() / m_scale;
    m_cy += pixels.y() / m_scale;
}

QPointF Graph::toPlane(const QPointF &pos, const QSizeF &size) const
{
    return {m_cx + (pos.x() - size.width() / 2) / m_scale, m_cy - (pos.y() - size.height() / 2) / m_scale};
}

void Graph::zoomAt(double factor, const QPointF &pos, const QSizeF &size)
{
    const QPointF before = toPlane(pos, size);
    m_scale = std::clamp(m_scale * factor, 0.5, 50000.0);
    const QPointF after = toPlane(pos, size);
    m_cx += before.x() - after.x();
    m_cy += before.y() - after.y();
}

void Graph::paint(QPainter *p, const QSizeF &size) const
{
    const double w = size.width(), h = size.height();
    if (w < 2 || h < 2)
        return;
    p->setRenderHint(QPainter::Antialiasing);
    QFont font = p->font();
    font.setPixelSize(11);
    p->setFont(font);
    auto toScreen = [&](double x, double y) { return QPointF(w / 2 + (x - m_cx) * m_scale, h / 2 - (y - m_cy) * m_scale); };

    // Grid: minor lines every step, major every 5, at least ~18 points apart.
    const double step = niceStep(18.0 / m_scale);
    const double major = niceStep(80.0 / m_scale);
    const QPointF topLeft = toPlane({0, 0}, size), bottomRight = toPlane({w, h}, size);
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
    for (int f = 0; f < Functions; ++f) {
        if (!m_expr[f])
            continue;
        QPainterPath path;
        bool haveLast = false;
        double lastY = 0;
        const int samples = int(w * 2);
        for (int i = 0; i <= samples; ++i) {
            const double sx = i / 2.0;
            expr::Env env;
            env.x = toPlane({sx, 0}, size).x();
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
