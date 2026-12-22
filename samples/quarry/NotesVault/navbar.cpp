#include "navbar.h"

#include <QMouseEvent>
#include <QPainter>

NavBar::NavBar(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void NavBar::addPage(const QString &icon, const QString &label)
{
    m_pages.append({icon, label});
    updateGeometry();
    update();
}

void NavBar::setCurrent(int index)
{
    if (index == m_current)
        return;
    m_current = index;
    update();
}

void NavBar::setAccent(const QColor &accent)
{
    m_accent = accent;
    update();
}

QSize NavBar::sizeHint() const
{
    const int em = fontMetrics().height();
    return {int(m_pages.size() * 4.5 * em), 4 * em};
}

QSize NavBar::minimumSizeHint() const
{
    const int em = fontMetrics().height();
    return {int(m_pages.size() * 3 * em), 4 * em};
}

int NavBar::indexAt(const QPoint &pos) const
{
    if (m_pages.isEmpty() || !rect().contains(pos))
        return -1;
    return std::min(int(m_pages.size()) - 1, pos.x() * int(m_pages.size()) / std::max(1, width()));
}

void NavBar::mousePressEvent(QMouseEvent *event)
{
    m_pressed = indexAt(event->position().toPoint());
    update();
}

void NavBar::mouseReleaseEvent(QMouseEvent *event)
{
    const int index = indexAt(event->position().toPoint());
    const bool tapped = index >= 0 && index == m_pressed;
    m_pressed = -1;
    update();
    if (tapped) {
        setCurrent(index);
        emit picked(index);
    }
}

void NavBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal em = fontMetrics().height();
    const QColor ink = palette().color(QPalette::PlaceholderText).darker(130);
    p.fillRect(rect(), palette().color(QPalette::Base));
    p.fillRect(QRectF(0, 0, width(), 1), QColor(0, 0, 0, 20));
    if (m_pages.isEmpty())
        return;
    const qreal slot = qreal(width()) / m_pages.size();
    // Android's fonts are pixel-sized (pointSizeF() is -1): scale whichever is set.
    auto scaled = [this](qreal factor, bool bold) {
        QFont f = font();
        if (f.pointSizeF() > 0)
            f.setPointSizeF(f.pointSizeF() * factor);
        else
            f.setPixelSize(qRound(f.pixelSize() * factor));
        f.setBold(bold);
        return f;
    };
    for (int i = 0; i < m_pages.size(); ++i) {
        const bool on = i == m_current;
        const qreal cx = slot * (i + 0.5);
        const QRectF pill(cx - (on ? 1.7 : 1.0) * em, 0.55 * em, (on ? 3.4 : 2.0) * em, 1.75 * em);
        QColor tint = on ? m_accent : ink;
        tint.setAlpha(on ? 40 : (i == m_pressed ? 30 : 0));
        p.setPen(Qt::NoPen);
        p.setBrush(tint);
        p.drawRoundedRect(pill, pill.height() / 2, pill.height() / 2);
        p.setOpacity(on ? 1.0 : 0.7);
        p.setFont(scaled(1.25, false));
        p.setPen(ink);
        p.drawText(pill, Qt::AlignCenter, m_pages.at(i).icon);
        p.setOpacity(1.0);
        p.setFont(scaled(0.8, on));
        p.setPen(on ? m_accent : ink);
        const QRectF label(slot * i, pill.bottom() + 0.15 * em, slot, 1.2 * em);
        p.drawText(label, Qt::AlignHCenter | Qt::AlignTop,
                   QFontMetrics(p.font()).elidedText(m_pages.at(i).label, Qt::ElideRight, int(slot - 4)));
    }
}
