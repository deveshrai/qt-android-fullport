#include "readouts.h"

#include "kit.h"

#include <QFontDatabase>
#include <QPainter>

using kit::em;

static const qreal kRow = 1.6; // em

Readouts::Readouts(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void Readouts::setReadings(const QList<Reading> &readings)
{
    const bool resized = readings.size() != m_readings.size();
    m_readings = readings;
    if (resized)
        updateGeometry();
    QStringList lines; // what a screen reader says
    for (const Reading &r : readings)
        lines << r.label + QLatin1Char(' ') + r.value + QLatin1Char(' ') + r.unit;
    setAccessibleDescription(lines.join(QLatin1Char('\n')));
    update();
}

void Readouts::setEmptyText(const QString &text)
{
    m_empty = text;
    update();
}

QSize Readouts::sizeHint() const { return {em(16), em(kRow) * int(qMax<qsizetype>(1, m_readings.size()))}; }

QSize Readouts::minimumSizeHint() const { return {em(8), sizeHint().height()}; }

void Readouts::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    if (m_readings.isEmpty()) {
        p.setPen(kit::colors().muted);
        p.drawText(rect(), Qt::AlignLeft | Qt::AlignVCenter, m_empty);
        return;
    }
    QFont number = kit::font(0.95, QFont::Bold);
    number.setFamilies({QFontDatabase::systemFont(QFontDatabase::FixedFont).family()});
    const QFont small = kit::font(0.8);
    int y = 0;
    for (const Reading &r : std::as_const(m_readings)) {
        QRect line(0, y, width(), em(kRow));
        y += line.height();
        auto atRight = [&](const QString &text, const QFont &font, const QColor &color, int gap) {
            const int w = QFontMetrics(font).horizontalAdvance(text);
            p.setFont(font);
            p.setPen(color);
            p.drawText(line, Qt::AlignRight | Qt::AlignVCenter, text);
            line.setRight(line.right() - w - gap);
        };
        if (!r.unit.isEmpty())
            atRight(r.unit, small, kit::colors().muted, em(0.35));
        atRight(r.value, number, r.warn ? m_warn : kit::colors().ink, em(0.5));
        p.setFont(font());
        p.setPen(kit::colors().muted);
        p.drawText(line, Qt::AlignLeft | Qt::AlignVCenter, fontMetrics().elidedText(r.label, Qt::ElideRight, line.width()));
    }
}
