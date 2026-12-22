#include "charts.h"

#include "money.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

static const QColor kIncome(0x22, 0xc5, 0x5e);
static const QColor kSpending(0x63, 0x66, 0xf1);
static const QColor kMuted(0x64, 0x74, 0x8b);

DonutChart::DonutChart(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(120, 120);
}

void DonutChart::setSlices(const QList<Slice> &slices, const QString &centerText)
{
    m_slices = slices;
    m_center = centerText;
    update();
}

void DonutChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const int side = std::min(width(), height()) - 12;
    const QRectF ring((width() - side) / 2.0, (height() - side) / 2.0, side, side);
    const qreal thickness = side * 0.16;
    qint64 total = 0;
    for (const Slice &s : m_slices)
        total += s.value;
    QPen pen;
    pen.setWidthF(thickness);
    pen.setCapStyle(Qt::FlatCap);
    const QRectF arcRect = ring.adjusted(thickness / 2, thickness / 2, -thickness / 2, -thickness / 2);
    if (total <= 0) {
        pen.setColor(QColor(0xe2, 0xe8, 0xf0));
        p.setPen(pen);
        p.drawEllipse(arcRect);
    } else {
        int start = 90 * 16; // from 12 o'clock, clockwise
        for (const Slice &s : m_slices) {
            const int span = -int(5760.0 * double(s.value) / double(total));
            pen.setColor(s.color);
            p.setPen(pen);
            p.drawArc(arcRect, start, span);
            start += span;
        }
    }
    p.setPen(palette().color(QPalette::WindowText));
    QFont f = font();
    f.setBold(true);
    if (f.pointSizeF() > 0) // Android's fonts are pixel-sized (pointSizeF() is -1)
        f.setPointSizeF(f.pointSizeF() * 1.4);
    else
        f.setPixelSize(qRound(f.pixelSize() * 1.4));
    p.setFont(f);
    p.drawText(ring, Qt::AlignCenter, m_center);
}

FlowChart::FlowChart(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(200, 180); // narrow enough for a small phone
}

void FlowChart::setMonths(const QList<Month> &months)
{
    m_months = months;
    update();
}

void FlowChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QFontMetrics fm(font());
    const int labelH = fm.height() + 6;
    const int axisW = fm.horizontalAdvance(QStringLiteral("$10,000")) + 8;
    const QRectF plot(axisW, 8, width() - axisW - 4, height() - labelH - 12);
    qint64 top = 1;
    for (const Month &m : m_months)
        top = std::max({top, m.income, m.spending});
    // Gridlines at quarters of a rounded maximum.
    const qint64 step = std::max<qint64>(1, ((top / 4 + 99999) / 100000) * 100000);
    top = step * 4;
    p.setPen(QColor(0, 0, 0, 25));
    for (int i = 0; i <= 4; ++i) {
        const qreal y = plot.bottom() - plot.height() * i / 4;
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.save();
        p.setPen(kMuted);
        p.drawText(QRectF(0, y - fm.height() / 2.0, axisW - 6, fm.height()),
                   Qt::AlignRight | Qt::AlignVCenter, Money::shortFormat(step * i));
        p.restore();
    }
    if (m_months.isEmpty())
        return;
    const qreal slot = plot.width() / m_months.size();
    const qreal bar = std::min<qreal>(slot * 0.3, 28);
    for (int i = 0; i < m_months.size(); ++i) {
        const Month &m = m_months.at(i);
        const qreal cx = plot.left() + slot * (i + 0.5);
        auto drawBar = [&](qreal x, qint64 v, const QColor &c) {
            const qreal h = plot.height() * double(v) / double(top);
            QPainterPath path;
            path.addRoundedRect(QRectF(x, plot.bottom() - h, bar, h), 4, 4);
            p.fillPath(path, c);
        };
        drawBar(cx - bar - 2, m.income, kIncome);
        drawBar(cx + 2, m.spending, kSpending);
        p.setPen(kMuted);
        p.drawText(QRectF(cx - slot / 2, plot.bottom() + 4, slot, labelH), Qt::AlignCenter, m.label);
    }
}
