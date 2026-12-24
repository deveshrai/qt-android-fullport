#include "pricechart.h"

#include "kit.h"

#include <QDateTime>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

using kit::em;

PriceChart::PriceChart(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(em(15));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void PriceChart::setBars(const QVariantList &bars)
{
    m_closes.clear();
    m_times.clear();
    for (const QVariant &b : bars) {
        m_closes << b.toMap().value(QStringLiteral("close")).toDouble();
        m_times << b.toMap().value(QStringLiteral("time")).toLongLong();
    }
    update();
}

void PriceChart::paintEvent(QPaintEvent *)
{
    if (m_closes.size() < 2)
        return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(kit::font(0.85));
    const QFontMetrics fm = p.fontMetrics();
    const auto [lo, hi] = std::minmax_element(m_closes.cbegin(), m_closes.cend());
    const double low = *lo, high = *hi, span = std::max(high - low, 1e-6);
    const qreal axis = fm.horizontalAdvance(QString::number(high, 'f', 2)) + em(0.6), right = width() - axis, top = em(0.5), bottom = height() - em(1.6);
    const bool rising = m_closes.last() >= m_closes.first();
    const QColor color = rising ? QColor(0x22, 0xc5, 0x5e) : QColor(0xef, 0x44, 0x44), quiet(0x7b, 0x8a, 0xa1);
    const int last = int(m_closes.size()) - 1;
    auto x = [&](int i) { return right * i / last; };
    for (int k = 0; k <= 4; ++k) {
        const qreal y = top + (bottom - top) * k / 4;
        p.setPen(QColor(148, 163, 184, 30));
        p.drawLine(QPointF(0, y), QPointF(right, y));
        p.setPen(quiet);
        p.drawText(QRectF(right + em(0.4), y - em(1), axis, em(2)), Qt::AlignLeft | Qt::AlignVCenter, QString::number(high - span * k / 4, 'f', 2));
    }
    QPolygonF line;
    for (int i = 0; i <= last; ++i)
        line << QPointF(x(i), bottom - (m_closes.at(i) - low) / span * (bottom - top));
    QPainterPath area;
    area.addPolygon(line);
    area.lineTo(right, bottom);
    area.lineTo(0, bottom);
    area.closeSubpath();
    QLinearGradient fill(0, top, 0, bottom);
    QColor strong = color, none = color;
    strong.setAlphaF(0.35f);
    none.setAlpha(0);
    fill.setColorAt(0, strong);
    fill.setColorAt(1, none);
    p.fillPath(area, fill);
    p.setPen(QPen(color, 2));
    p.drawPolyline(line);
    p.setPen(quiet);
    for (int i : {0, last / 2, last}) {
        const QString day = QLocale().toString(QDateTime::fromMSecsSinceEpoch(m_times.at(i)).date(), QStringLiteral("d MMM yy"));
        const qreal w = fm.horizontalAdvance(day);
        p.drawText(QPointF(std::clamp(x(i) - w / 2, 0.0, right - w), height() - em(0.3)), day);
    }
}
