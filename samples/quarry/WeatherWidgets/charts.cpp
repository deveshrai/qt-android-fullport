#include "charts.h"

#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

#include <algorithm>

using kit::em;

static const QColor kQuiet(0x94, 0xa3, 0xb8), kRain(0x7d, 0xd3, 0xfc), kWarm(0xfb, 0xbf, 0x24), kCold(0x60, 0xa5, 0xfa);

GlassCard::GlassCard(const QString &title, QWidget *parent)
    : Card({}, parent)
{
    setFill(QColor(255, 255, 255, 15), QColor(255, 255, 255, 20));
    body()->setContentsMargins(em(0.8), em(0.6), em(0.8), em(0.7));
    body()->setSpacing(em(0.2));
    auto head = new ElideLabel(title.toUpper(), kQuiet, 0.78, QFont::Bold);
    QFont f = head->font();
    f.setLetterSpacing(QFont::AbsoluteSpacing, 1);
    head->setFont(f);
    body()->addWidget(head);
}

Sparkline::Sparkline(int heightEm, QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(em(heightEm));
}

void Sparkline::setValues(const QList<double> &values, const QList<double> &second)
{
    m_values = values;
    m_second = second;
    update();
}

void Sparkline::paintEvent(QPaintEvent *)
{
    const QList<double> all = m_values + m_second;
    if (all.size() < 2)
        return;
    const auto [lo, hi] = std::minmax_element(all.begin(), all.end());
    const double span = qMax(1.0, *hi - *lo), low = *lo;
    auto points = [&](const QList<double> &values) {
        QPolygonF line;
        for (int i = 0; i < values.size(); ++i)
            line << QPointF(qreal(width()) * i / qMax(1, int(values.size()) - 1), height() * (0.9 - (values.at(i) - low) / span * 0.8));
        return line;
    };
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QPolygonF line = points(m_values);
    QPainterPath area;
    area.addPolygon(line);
    area.lineTo(width(), height());
    area.lineTo(0, height());
    area.closeSubpath();
    QColor fill = kWarm;
    fill.setAlphaF(0.15f);
    p.fillPath(area, fill);
    p.setPen(QPen(kWarm, 2.5));
    p.drawPolyline(line);
    if (m_second.size() > 1) {
        p.setPen(QPen(kCold, 2.5));
        p.drawPolyline(points(m_second));
    }
}

HoursView::HoursView(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void HoursView::setHours(const QList<Wx::Hour> &hours)
{
    m_hours = hours;
    updateGeometry();
    update();
}

QSize HoursView::sizeHint() const { return {int(m_hours.size()) * em(3.4), em(5)}; }

void HoursView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const int w = em(3.4);
    for (int i = 0; i < m_hours.size(); ++i) {
        const Wx::Hour &h = m_hours.at(i);
        auto line = [&](double y, const QString &text, const QFont &font, const QColor &ink) {
            p.setFont(font);
            p.setPen(ink);
            p.drawText(QRect(i * w, em(y), w, em(1.6)), Qt::AlignCenter, text);
        };
        line(-0.2, h.time, kit::font(0.85), kQuiet);
        line(1.1, Wx::icon(h.kind), kit::font(1.3), Qt::white);
        line(2.4, Wx::temp(h.temp), kit::font(1), Qt::white);
        if (h.chance >= 20)
            line(3.5, QStringLiteral("%1%").arg(h.chance), kit::font(0.8), kRain);
    }
}

static std::pair<double, double> scale(const QList<Range> &ranges)
{
    double lo = 1000, hi = -1000;
    for (const Range &r : ranges) {
        lo = qMin(lo, r.lo);
        hi = qMax(hi, r.hi);
    }
    return {lo, qMax(1.0, hi - lo)};
}

WeekView::WeekView(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void WeekView::setDays(const QList<Range> &days, double now)
{
    m_days = days;
    m_now = now;
    updateGeometry();
    update();
}

QSize WeekView::sizeHint() const { return {em(20), em(1.75) * int(m_days.size())}; }

void WeekView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const auto [lo, span] = scale(m_days);
    const int h = em(1.75);
    const int name = width() >= em(22) ? em(5.6) : em(4.8);
    for (int i = 0; i < m_days.size(); ++i) {
        const Range &d = m_days.at(i);
        int x = 0;
        auto cell = [&](int w, const QString &text, const QFont &font, const QColor &ink, Qt::Alignment align) {
            p.setFont(font);
            p.setPen(ink);
            p.drawText(QRect(x, i * h, w, h), int(align | Qt::AlignVCenter), p.fontMetrics().elidedText(text, Qt::ElideRight, w));
            x += w;
        };
        cell(name, d.name, kit::font(1), Qt::white, Qt::AlignLeft);
        cell(em(1.9), d.icon, kit::font(1), Qt::white, Qt::AlignHCenter);
        cell(em(2.3), d.note, kit::font(0.85), kRain, Qt::AlignHCenter);
        cell(em(1.9), Wx::temp(d.lo), kit::font(1), kQuiet, Qt::AlignRight);
        const qreal b = em(0.35);
        const QRectF track(x + em(0.5), i * h + (h - b) / 2, width() - em(2.3) - x - em(0.5), b);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 26));
        p.drawRoundedRect(track, b / 2, b / 2);
        const QRectF bar(track.left() + track.width() * (d.lo - lo) / span, track.top(), qMax(b, track.width() * (d.hi - d.lo) / span), b);
        QLinearGradient colors(bar.topLeft(), bar.topRight());
        colors.setColorAt(0, kCold);
        colors.setColorAt(1, kWarm);
        p.setBrush(colors);
        p.drawRoundedRect(bar, b / 2, b / 2);
        if (d.marked) { // now, on today's bar
            p.setPen(QPen(QColor(0x0f, 0x17, 0x2a), 2));
            p.setBrush(Qt::white);
            p.drawEllipse(QPointF(track.left() + track.width() * qBound(0.0, (m_now - lo) / span, 1.0), track.center().y()), em(0.3), em(0.3));
        }
        x = width() - em(2.3);
        cell(em(2.3), Wx::temp(d.hi), kit::font(1), Qt::white, Qt::AlignRight);
    }
}

YearsView::YearsView(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void YearsView::setYears(const QList<Range> &years)
{
    m_years = years;
    updateGeometry();
    update();
}

QSize YearsView::sizeHint() const { return {em(16), em(1.15) * int(m_years.size())}; }

void YearsView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(kit::font(0.9));
    const auto [lo, span] = scale(m_years);
    const int h = em(1.15), left = em(3.5), right = em(5);
    const QColor accent = kit::colors().accent;
    for (int i = 0; i < m_years.size(); ++i) {
        const Range &y = m_years.at(i);
        p.setPen(y.marked ? accent : kQuiet);
        p.drawText(QRect(0, i * h, left, h), Qt::AlignLeft | Qt::AlignVCenter, y.name);
        p.setPen(kit::colors().ink);
        p.drawText(QRect(width() - right, i * h, right, h), Qt::AlignRight | Qt::AlignVCenter, Wx::temp(y.lo) + QStringLiteral(" / ") + Wx::temp(y.hi));
        const qreal room = width() - left - right, b = em(0.55);
        p.setPen(Qt::NoPen);
        p.setBrush(y.marked ? accent : QColor(0x47, 0x55, 0x69));
        p.drawRoundedRect(QRectF(left + room * (y.lo - lo) / span, i * h + (h - b) / 2, qMax(4.0, room * (y.hi - y.lo) / span), b), b / 2, b / 2);
    }
}
