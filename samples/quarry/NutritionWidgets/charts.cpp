#include "charts.h"

#include "kit.h"

#include <QDate>
#include <QLocale>
#include <QPainter>

using kit::em;

static double number(const QVariant &row, const char *key) { return row.toMap().value(QLatin1String(key)).toDouble(); }

static const QColor kGreen(0x16, 0xa3, 0x4a), kAmber(0xf5, 0x9e, 0x0b), kTrack(0xe7, 0xef, 0xe9);

Ring::Ring(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(em(9), em(9));
}

void Ring::setValues(double value, double goal)
{
    m_value = value;
    m_goal = goal;
    update();
}

void Ring::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF box = QRectF(rect()).adjusted(em(0.6), em(0.6), -em(0.6), -em(0.6));
    p.setPen(QPen(kTrack, em(0.9)));
    p.drawEllipse(box);
    const double share = qMin(1.0, m_value / qMax(1.0, m_goal));
    if (share > 0) {
        p.setPen(QPen(m_value > m_goal * 1.05 ? kAmber : kGreen, em(0.9), Qt::SolidLine, Qt::RoundCap));
        p.drawArc(box, 90 * 16, int(-360 * 16 * share));
    }
    p.setPen(kit::colors().ink);
    p.setFont(kit::font(2.1, QFont::Bold));
    p.drawText(QRectF(0, 0, width(), height() / 2.0 + em(0.7)), Qt::AlignHCenter | Qt::AlignBottom, QString::number(qRound(m_value)));
    p.setPen(kit::colors().muted);
    p.setFont(kit::font(0.9));
    p.drawText(QRectF(0, height() / 2.0 + em(0.7), width(), em(2)), Qt::AlignHCenter | Qt::AlignTop, tr("of %1 kcal").arg(qRound(m_goal)));
}

GoalBar::GoalBar(const QString &name, const QColor &color, QWidget *parent)
    : QWidget(parent), m_name(name), m_color(color)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void GoalBar::setValues(double value, double goal)
{
    m_value = value;
    m_goal = goal;
    update();
}

QSize GoalBar::sizeHint() const { return {em(9), em(1.75)}; }

void GoalBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(kit::colors().ink);
    p.drawText(rect(), Qt::AlignLeft | Qt::AlignTop, m_name);
    p.setPen(kit::colors().muted);
    p.drawText(rect(), Qt::AlignRight | Qt::AlignTop, tr("%1 / %2 g").arg(qRound(m_value)).arg(qRound(m_goal)));
    const qreal h = em(0.45);
    QRectF bar(0, height() - h, width(), h);
    p.setPen(Qt::NoPen);
    p.setBrush(kTrack);
    p.drawRoundedRect(bar, h / 2, h / 2);
    bar.setWidth(bar.width() * qBound(0.0, m_value / qMax(1.0, m_goal), 1.0));
    p.setBrush(m_color);
    p.drawRoundedRect(bar, h / 2, h / 2);
}

DayBars::DayBars(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(em(11));
}

void DayBars::setDays(const QVariantList &rows, double goal)
{
    m_rows = rows;
    m_goal = goal;
    update();
}

void DayBars::paintEvent(QPaintEvent *)
{
    if (m_rows.isEmpty())
        return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(kit::font(0.8));
    double top = m_goal * 1.3;
    for (const QVariant &r : std::as_const(m_rows))
        top = qMax(top, number(r, "kcal"));
    const int n = int(m_rows.size());
    const qreal h = height() - em(1.4), slot = qreal(width()) / n, bar = qMax(2.0, slot * 0.6);
    for (int i = 0; i < n; ++i) {
        const double kcal = number(m_rows.at(i), "kcal");
        const bool logged = m_rows.at(i).toMap().value(QStringLiteral("logged")).toBool();
        const qreal bh = qMax(2.0, h * kcal / top);
        p.fillRect(QRectF(i * slot + (slot - bar) / 2, h - bh, bar, bh),
                   !logged ? kTrack : qAbs(kcal - m_goal) <= m_goal * 0.1 ? kGreen : kcal > m_goal ? kAmber : QColor(0x86, 0xef, 0xac));
        if (n > 7 && i % 5)
            continue;
        const QDate day = QDate::fromString(m_rows.at(i).toMap().value(QStringLiteral("day")).toString(), Qt::ISODate);
        p.setPen(kit::colors().muted);
        p.drawText(QRectF((i + 0.5) * slot - em(2), h, em(4), height() - h), Qt::AlignHCenter | Qt::AlignBottom,
                   QLocale().toString(day, n <= 7 ? QStringLiteral("ddd") : QStringLiteral("d/M")));
    }
    p.setPen(QPen(kit::colors().ink, 1, Qt::DashLine));
    const qreal y = h - h * m_goal / top;
    p.drawLine(QPointF(0, y), QPointF(width(), y));
}

WeightLine::WeightLine(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(em(7));
}

void WeightLine::setDays(const QVariantList &rows, double goal)
{
    m_rows = rows;
    m_goal = goal;
    update();
}

void WeightLine::paintEvent(QPaintEvent *)
{
    double lo = m_goal, hi = m_goal;
    for (const QVariant &r : std::as_const(m_rows)) {
        const double kg = number(r, "weight");
        if (kg > 0) {
            lo = qMin(lo, kg);
            hi = qMax(hi, kg);
        }
    }
    lo -= 0.5;
    hi += 0.5;
    QPolygonF line;
    for (int i = 0; i < m_rows.size(); ++i)
        if (const double kg = number(m_rows.at(i), "weight"); kg > 0)
            line << QPointF(3 + (width() - 6.0) * i / qMax(1, int(m_rows.size()) - 1), height() - (kg - lo) / (hi - lo) * height());
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal y = height() - (m_goal - lo) / (hi - lo) * height();
    p.setPen(QPen(kit::colors().muted, 1, Qt::DashLine));
    p.drawLine(QPointF(0, y), QPointF(width(), y));
    p.setPen(QPen(kGreen, 2.5));
    if (line.size() > 1)
        p.drawPolyline(line);
    p.setPen(Qt::NoPen);
    p.setBrush(kGreen);
    for (const QPointF &at : std::as_const(line))
        p.drawEllipse(at, 3, 3);
}
