#include "pricechart.h"

#include <QDateTime>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>

PriceChart::PriceChart(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(fontMetrics().height() * 9);
}

QSize PriceChart::sizeHint() const { return QSize(fontMetrics().height() * 30, fontMetrics().height() * 14); }

void PriceChart::setBars(const QVariantList &bars, bool rising)
{
    m_bars = bars;
    m_rising = rising;
    update();
}

void PriceChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (m_bars.size() < 2)
        return;
    QList<double> close;
    for (const QVariant &b : m_bars)
        close << b.toMap().value(QStringLiteral("close")).toDouble();
    const double lo = *std::min_element(close.begin(), close.end()), hi = *std::max_element(close.begin(), close.end());
    const QFontMetrics fm = fontMetrics();
    const QLocale en(QLocale::English);
    const int axisW = fm.horizontalAdvance(en.toString(hi, 'f', 2)) + fm.height() / 2;
    const QRectF plot(0, fm.height() * 0.5, width() - axisW, height() - fm.height() * 2);
    const double span = std::max(hi - lo, hi * 0.001 + 1e-9);
    auto pt = [&](int i) {
        return QPointF(plot.left() + plot.width() * i / (close.size() - 1), plot.bottom() - (close[i] - lo) / span * plot.height());
    };
    const QColor line = m_rising ? QColor(0x16, 0xa3, 0x4a) : QColor(0xdc, 0x26, 0x26);

    // Gridlines and prices at a quarter of the range each.
    for (int k = 0; k <= 4; ++k) {
        const double y = plot.bottom() - plot.height() * k / 4;
        p.setPen(QColor(0, 0, 0, 20));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(QColor(0x6b, 0x72, 0x80));
        p.drawText(QRectF(plot.right() + 4, y - fm.height() / 2.0, axisW, fm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                   en.toString(lo + span * k / 4, 'f', 2));
    }
    QPainterPath path(pt(0));
    for (int i = 1; i < close.size(); ++i)
        path.lineTo(pt(i));
    QPainterPath area = path;
    area.lineTo(plot.right(), plot.bottom());
    area.lineTo(plot.left(), plot.bottom());
    area.closeSubpath();
    QLinearGradient fill(0, plot.top(), 0, plot.bottom());
    fill.setColorAt(0, QColor(line.red(), line.green(), line.blue(), 70));
    fill.setColorAt(1, QColor(line.red(), line.green(), line.blue(), 0));
    p.fillPath(area, fill);
    p.setPen(QPen(line, 2));
    p.drawPath(path);

    // Dates: the first, the middle and the last.
    p.setPen(QColor(0x6b, 0x72, 0x80));
    for (int i : {0, int(close.size() / 2), int(close.size() - 1)}) {
        const QDateTime t = QDateTime::fromMSecsSinceEpoch(m_bars[i].toMap().value(QStringLiteral("time")).toLongLong());
        const QString label = en.toString(t.date(), QStringLiteral("d MMM yy"));
        const double x = pt(i).x();
        const int w = fm.horizontalAdvance(label);
        p.drawText(QRectF(std::clamp(x - w / 2.0, 0.0, plot.right() - w), plot.bottom() + 4, w, fm.height()), Qt::AlignCenter, label);
    }
}
