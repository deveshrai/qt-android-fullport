#include "controls.h"

#include "kit.h"

#include <QKeyEvent>
#include <QPainter>

using kit::em;

// --- RoundButton ---

RoundButton::RoundButton(QWidget *parent)
    : QAbstractButton(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setFocusPolicy(Qt::TabFocus);
}

void RoundButton::setFilled(bool filled)
{
    m_filled = filled;
    update();
}

void RoundButton::setOn(bool on)
{
    m_on = on;
    update();
}

void RoundButton::setSide(qreal em)
{
    m_side = em;
    updateGeometry();
}

QSize RoundButton::sizeHint() const { return {em(m_side), em(m_side)}; }

void RoundButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor accent = kit::colors().accent;
    if (m_filled || isDown() || underMouse()) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_filled ? (isDown() ? QColor(0xd9, 0xdb, 0xe2) : QColor(Qt::white)) : isDown() ? kit::colors().button : kit::colors().alternate);
        p.drawEllipse(rect());
    }
    if (hasFocus()) {
        p.setPen(QPen(accent, 2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(rect().adjusted(1, 1, -1, -1));
    }
    const int side = qRound(width() * (m_filled ? 0.42 : 0.46));
    p.setOpacity(m_filled || m_on ? 1 : 0.75);
    icon().paint(&p, QRect((width() - side) / 2, (height() - side) / 2, side, side));
    p.setOpacity(1);
    if (m_on) {
        p.setPen(Qt::NoPen);
        p.setBrush(accent);
        const qreal dot = em() * 0.25;
        p.drawEllipse(QRectF((width() - dot) / 2, height() * 0.92 - dot, dot, dot));
    }
}

// --- SeekBar ---

SeekBar::SeekBar(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFocusPolicy(Qt::TabFocus);
}

QSize SeekBar::sizeHint() const { return {em(12), em(1.6)}; }
QSize SeekBar::minimumSizeHint() const { return {em(4), em(1.6)}; }

double SeekBar::at(double x) const { return qBound(0.0, (x - em(0.55)) / qMax(1, width() - em(1.1)), 1.0); }

void SeekBar::setValue(double value)
{
    m_value = qBound(0.0, value, 1.0);
    if (!m_dragging)
        update();
}

void SeekBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    const double value = m_dragging ? m_dragged : m_value, thick = em() * 0.3, side = em() * (m_dragging || hasFocus() ? 1.1 : 0.8);
    const QRectF track(em(0.55), (height() - thick) / 2, width() - em(1.1), thick);
    p.setBrush(QColor(255, 255, 255, 46));
    p.drawRoundedRect(track, thick / 2, thick / 2);
    p.setBrush(Qt::white);
    p.drawRoundedRect(QRectF(track.left(), track.top(), track.width() * value, thick), thick / 2, thick / 2);
    p.drawEllipse(QRectF(track.left() + track.width() * value - side / 2, (height() - side) / 2, side, side));
}

void SeekBar::mousePressEvent(QMouseEvent *event)
{
    m_dragging = true;
    m_dragged = at(event->position().x());
    update();
}

void SeekBar::mouseMoveEvent(QMouseEvent *event)
{
    m_dragged = at(event->position().x());
    update();
}

void SeekBar::mouseReleaseEvent(QMouseEvent *)
{
    m_dragging = false;
    m_value = m_dragged; // until the player says where it got to
    update();
    emit moved(m_dragged);
}

void SeekBar::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right)
        emit moved(qBound(0.0, m_value + (event->key() == Qt::Key_Right ? 0.05 : -0.05), 1.0));
    else
        QWidget::keyPressEvent(event);
}
