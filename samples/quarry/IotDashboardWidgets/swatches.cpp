#include "swatches.h"

#include "kit.h"

#include <QMouseEvent>
#include <QPainter>

using kit::em;

Swatches::Swatches(QWidget *parent)
    : QWidget(parent), m_colors({0x38bdf8, 0x0284c7, 0x14b8a6, 0x22c55e, 0xf59e0b, 0xef4444, 0x8b5cf6, 0x64748b}), m_current(m_colors.first())
{
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void Swatches::setCurrent(const QColor &color)
{
    m_current = color;
    update();
}

QSize Swatches::sizeHint() const { return {em(2.0 * m_colors.size()), em(2)}; }
QSize Swatches::minimumSizeHint() const { return {em(1.2 * m_colors.size()), em(2)}; }

QRectF Swatches::swatch(int i) const
{
    const qreal step = qMin(em(2.0) * 1.0, width() / qreal(m_colors.size()));
    return QRectF(i * step, (height() - step) / 2, step, step).adjusted(2, 2, -2, -2);
}

void Swatches::mouseReleaseEvent(QMouseEvent *event)
{
    for (int i = 0; i < m_colors.size(); ++i)
        if (swatch(i).contains(event->position()))
            setCurrent(m_colors.at(i));
}

void Swatches::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < m_colors.size(); ++i) {
        const bool on = m_colors.at(i).rgb() == m_current.rgb();
        p.setPen(on ? QPen(Qt::white, 3) : QPen(Qt::NoPen));
        p.setBrush(m_colors.at(i));
        p.drawEllipse(swatch(i).adjusted(1.5, 1.5, -1.5, -1.5));
    }
}
