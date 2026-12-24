#include "cup.h"

#include <QPainter>
#include <QPainterPath>

#include <cmath>

// Drawn in a 200 × 200 space.
static const double kTop = 66, kBottom = 164, kTopL = 46, kTopR = 154, kBotL = 62, kBotR = 138, kCorner = 16;

static double levelY(double f) { return kBottom - std::clamp(f, 0.0, 1.0) * (kBottom - kTop - 6); }
static double leftAt(double y) { return kTopL + (kBotL - kTopL) * (y - kTop) / (kBottom - kTop); }
static double rightAt(double y) { return kTopR + (kBotR - kTopR) * (y - kTop) / (kBottom - kTop); }

static QPainterPath outline()
{
    QPainterPath p(QPointF(kTopL, kTop));
    p.lineTo(kBotL, kBottom - kCorner);
    p.quadTo(kBotL + 1, kBottom, kBotL + kCorner, kBottom);
    p.lineTo(kBotR - kCorner, kBottom);
    p.quadTo(kBotR - 1, kBottom, kBotR, kBottom - kCorner);
    p.lineTo(kTopR, kTop);
    return p;
}

static QPainterPath handle(double radius)
{
    const QRectF box(155 - radius, 104 - radius, 2 * radius, 2 * radius);
    QPainterPath p;
    p.arcMoveTo(box, 69);
    p.arcTo(box, 69, -140);
    return p;
}

void paintCup(QPainter *p, const QRectF &rect, const CupState &cup)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const double s = std::min(rect.width(), rect.height()) / 200;
    p->translate(rect.center().x() - 100 * s, rect.center().y() - 100 * s);
    p->scale(s, s);
    p->setPen(Qt::NoPen);
    if (cup.saucer) {
        p->setBrush(QColor(0xe7, 0xe1, 0xda));
        p->drawEllipse(QRectF(20, 158, 160, 22));
        p->setBrush(QColor(0xf5, 0xf1, 0xec));
        p->drawEllipse(QRectF(30, 156, 140, 15));
    }
    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(QColor(255, 255, 255, 217), 9, Qt::SolidLine, Qt::FlatCap));
    p->drawPath(handle(20));
    p->setPen(QPen(QColor(120, 110, 100, 89), 2, Qt::SolidLine, Qt::FlatCap));
    p->drawPath(handle(24));

    p->setPen(Qt::NoPen);
    p->setBrush(QColor(255, 255, 255, 140));
    p->drawPath(outline());
    for (const Layer &l : cup.layers) {
        const double y0 = levelY(l.from), y1 = levelY(l.to);
        if (y0 - y1 < 0.3)
            continue;
        const double l0 = leftAt(y0), r0 = rightAt(y0), l1 = leftAt(y1), r1 = rightAt(y1), c = std::min(kCorner, y0 - y1);
        QPainterPath path;
        if (l.from <= 0) {
            path.moveTo(l0 + kCorner, y0);
            path.quadTo(l0, y0, l0 + 1.5 * c / kCorner, y0 - c);
        } else {
            path.moveTo(l0, y0);
        }
        path.lineTo(l1, y1);
        if (l.wavy) {
            const int bumps = 6;
            const double w = (r1 - l1) / bumps;
            for (int i = 0; i < bumps; ++i)
                path.quadTo(l1 + w * (i + 0.5), y1 - 2 * (2.2 + std::sin(cup.phase + i * 1.3)), l1 + w * (i + 1), y1);
        } else {
            path.lineTo(r1, y1);
        }
        if (l.from <= 0) {
            path.lineTo(r0 - 1.5 * c / kCorner, y0 - c);
            path.quadTo(r0, y0, r0 - kCorner, y0);
        } else {
            path.lineTo(r0, y0);
        }
        path.closeSubpath();
        p->setBrush(l.color);
        p->drawPath(path);
    }

    // The glass itself: its outline and a highlight.
    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(QColor(90, 80, 70, 140), 2.5));
    p->drawPath(outline());
    p->setPen(QPen(QColor(255, 255, 255, 178), 3));
    p->drawLine(QPointF(56, 78), QPointF(66, 146));

    // Steam: three wisps that sway and fade.
    if (cup.steam > 0.01) {
        p->setPen(QPen(QColor(255, 255, 255, int(140 * cup.steam)), 4));
        for (int i = 0; i < 3; ++i) {
            const double x = 78 + i * 22, sway = std::sin(cup.phase * 0.7 + i) * 7;
            QPainterPath wisp(QPointF(x, 58));
            wisp.cubicTo(x + sway, 44, x - sway, 30, x + sway * 0.6, 12 + 6 * (1 - cup.steam));
            p->drawPath(wisp);
        }
    }
    p->restore();
}
