#include "plots.h"

#include "designer.h"

#include <QPainter>
#include <QPainterPath>
#include <QQmlEngine>

#include <algorithm>

namespace {

// Painted again whenever the design changes. Asked of the engine, which makes the Designer
// if nothing has used it yet.
void follow(QQuickPaintedItem *item)
{
    item->setAntialiasing(true);
    if (auto *d = qmlEngine(item)->singletonInstance<Designer *>("NozzleDesigner", "Designer"))
        QObject::connect(d, &Designer::designChanged, item, [item] { item->update(); });
}

} // namespace

QColor machColour(double m, double max)
{
    const double t = std::clamp(m / std::max(max, 1.0), 0.0, 1.0);
    static const double stops[5][4] = {{0, 30, 64, 175}, {0.25, 14, 165, 233}, {0.5, 34, 197, 94}, {0.75, 250, 204, 21}, {1, 239, 68, 68}};
    for (int w = 0; w + 1 < 5; ++w)
        if (t <= stops[w + 1][0]) {
            const double u = (t - stops[w][0]) / (stops[w + 1][0] - stops[w][0]);
            return QColor(int(stops[w][1] + u * (stops[w + 1][1] - stops[w][1])), int(stops[w][2] + u * (stops[w + 1][2] - stops[w][2])),
                          int(stops[w][3] + u * (stops[w + 1][3] - stops[w][3])));
        }
    return QColor(239, 68, 68);
}

void ProfileView::componentComplete()
{
    QQuickPaintedItem::componentComplete();
    follow(this);
}

void ProfileView::paint(QPainter *p)
{
    Designer *dz = Designer::instance();
    if (!dz) return;
    const Nozzle::Design &d = dz->design();
    const QRectF area = boundingRect().adjusted(m_em * 2, m_em * 2.2, -m_em * 2, -m_em * 2);
    // A grid.
    p->setPen(QPen(QColor(30, 41, 59), 1));
    for (int k = 1; k < 8; ++k) {
        p->drawLine(QPointF(width() * k / 8, 0), QPointF(width() * k / 8, height()));
        p->drawLine(QPointF(0, height() * k / 8), QPointF(width(), height() * k / 8));
    }
    if (d.contour.size() < 2 || area.width() <= 0 || area.height() <= 0) return;
    double rmax = 0;
    for (const auto &c : d.contour) rmax = std::max(rmax, c.second);
    const double s = std::min(area.width() / d.length, area.height() / (2 * rmax));
    const double x0 = area.center().x() - d.length * s / 2, mid = area.center().y();
    QPainterPath top, bottom, body;
    for (size_t i = 0; i < d.contour.size(); ++i) {
        const QPointF a(x0 + d.contour[i].first * s, mid - d.contour[i].second * s), b(x0 + d.contour[i].first * s, mid + d.contour[i].second * s);
        if (i == 0) { top.moveTo(a); bottom.moveTo(b); }
        else { top.lineTo(a); bottom.lineTo(b); }
    }
    body = top;
    for (size_t i = d.contour.size(); i-- > 0;) body.lineTo(x0 + d.contour[i].first * s, mid + d.contour[i].second * s);
    body.closeSubpath();
    p->fillPath(body, QColor(56, 189, 248, 38));
    p->setPen(QPen(QColor(148, 163, 184, 120), 1));
    p->drawLine(QPointF(area.left() - m_em, mid), QPointF(area.right() + m_em, mid));
    const double tx = x0 + d.xThroat * s;
    p->setPen(QPen(QColor(148, 163, 184, 110), 1));
    p->drawLine(QPointF(tx, area.top() - m_em), QPointF(tx, area.bottom() + m_em));
    QFont f = p->font();
    f.setPixelSize(int(m_em * 0.8));
    p->setFont(f);
    p->setPen(QColor(251, 146, 60));
    p->drawText(QPointF(tx + m_em * 0.4, area.top() - m_em * 0.6), QObject::tr("throat"));
    p->setPen(QPen(QColor(56, 189, 248), std::max(2.0, m_em * 0.14), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->drawPath(top);
    p->drawPath(bottom);
}

void FlowView::componentComplete()
{
    QQuickPaintedItem::componentComplete();
    follow(this);
}

void FlowView::paint(QPainter *p)
{
    Designer *dz = Designer::instance();
    if (!dz) return;
    const Nozzle::Design &d = dz->design();
    const auto flow = d.flow();
    if (flow.size() < 2) return;
    const double gap = m_em;
    const QRectF map(0, 0, width(), (height() - gap) * 0.68), chart(0, map.bottom() + gap, width(), height() - map.height() - gap);
    p->fillRect(map, QColor(7, 13, 24));
    p->fillRect(chart, QColor(7, 13, 24));
    // The section, each column coloured by the Mach number there, the wall over it.
    double rmax = 0, mmax = 1;
    for (const auto &c : d.contour) rmax = std::max(rmax, c.second);
    for (const auto &f : flow) mmax = std::max(mmax, f.mach);
    const double s = std::min(map.width() * 0.94 / d.length, map.height() * 0.46 / rmax);
    const double x0 = (map.width() - d.length * s) / 2, mid = map.center().y();
    size_t k = 1;
    QPainterPath top, bottom;
    for (int px = int(x0); px <= int(x0 + d.length * s); ++px) {
        const double x = (px - x0) / s;
        while (k + 1 < d.contour.size() && d.contour[k].first < x) ++k;
        const auto a = d.contour[k - 1], b = d.contour[k];
        const double t = b.first > a.first ? std::clamp((x - a.first) / (b.first - a.first), 0.0, 1.0) : 0;
        const double r = a.second + t * (b.second - a.second), m = flow[k - 1].mach + t * (flow[k].mach - flow[k - 1].mach);
        p->fillRect(QRectF(px, mid - r * s, 1.5, 2 * r * s), machColour(m, mmax));
        if (top.isEmpty()) { top.moveTo(px, mid - r * s); bottom.moveTo(px, mid + r * s); }
        else { top.lineTo(px, mid - r * s); bottom.lineTo(px, mid + r * s); }
    }
    p->setPen(QPen(QColor(226, 232, 240), std::max(1.5, m_em * 0.1)));
    p->drawPath(top);
    p->drawPath(bottom);
    // Mach (scaled to its largest), p/pc and T/Tc along the nozzle.
    const QRectF plot = chart.adjusted(m_em * 0.8, m_em * 0.8, -m_em * 0.8, -m_em * 0.8);
    auto line = [&](auto value, const QColor &c) {
        QPainterPath path;
        for (size_t i = 0; i < flow.size(); ++i) {
            const QPointF pt(plot.left() + flow[i].x / d.length * plot.width(), plot.bottom() - value(flow[i]) * plot.height());
            if (i == 0) path.moveTo(pt); else path.lineTo(pt);
        }
        p->setPen(QPen(c, std::max(1.5, m_em * 0.12)));
        p->drawPath(path);
    };
    line([&](const Nozzle::Flow &f) { return f.mach / mmax; }, QColor(56, 189, 248));
    line([](const Nozzle::Flow &f) { return f.p; }, QColor(249, 115, 22));
    line([](const Nozzle::Flow &f) { return f.t; }, QColor(167, 139, 250));
}
