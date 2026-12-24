#include "mapview.h"

#include "tiles.h"

#include <QPainter>
#include <QMouseEvent>
#include <QPainterPath>
#include <QTouchEvent>
#include <QWheelEvent>

#include <cmath>

QColor ramp(double f)
{
    f = std::clamp(f, 0.0, 1.0);
    static const QColor stops[] = {QColor(0x25, 0x63, 0xeb), QColor(0x10, 0xb9, 0x81), QColor(0xea, 0xb3, 0x08), QColor(0xdc, 0x26, 0x26)};
    const double x = f * 3;
    const int i = std::min(2, int(x));
    const double t = x - i;
    const QColor &a = stops[i], &b = stops[i + 1];
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t, a.blueF() + (b.blueF() - a.blueF()) * t);
}

MapView::MapView(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_AcceptTouchEvents);
    connect(Tiles::instance(), &Tiles::ready, this, [this] { update(); });
}

void MapView::setTrack(const QVariantList &t)
{
    m_track = t;
    m_world.clear();
    m_values.clear();
    m_lo = 1e18;
    m_hi = -1e18;
    for (const QVariant &v : t) {
        const QVariantList p = v.toList();
        m_world << QPointF(Tiles::lonToX(p.value(1).toDouble(), 0), Tiles::latToY(p.value(0).toDouble(), 0));
        const double value = p.value(2).toDouble();
        m_values << value;
        if (!std::isnan(value)) {
            m_lo = std::min(m_lo, value);
            m_hi = std::max(m_hi, value);
        }
    }
    fit();
    emit trackChanged();
}

void MapView::setMarker(int c)
{
    if (c == m_marker)
        return;
    m_marker = c;
    update();
    emit markerChanged();
}

void MapView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_fitted) // until it's moved or zoomed by hand
        fit();
}

void MapView::fit()
{
    m_fitted = true;
    if (m_world.isEmpty() || width() < 10 || height() < 10)
        return;
    double x0 = 1, y0 = 1, x1 = 0, y1 = 0;
    for (const QPointF &p : m_world) {
        x0 = std::min(x0, p.x()); x1 = std::max(x1, p.x());
        y0 = std::min(y0, p.y()); y1 = std::max(y1, p.y());
    }
    const QSizeF box(x1 - x0, y1 - y0);
    m_cx = (x0 + x1) / 2;
    m_cy = (y0 + y1) / 2;
    // The deepest zoom at which the track fits with a margin.
    m_zoom = 2;
    for (int z = 18; z >= 2; --z) {
        const double scale = 256.0 * (1 << z);
        if (box.width() * scale < width() * 0.85 && box.height() * scale < height() * 0.85) {
            m_zoom = z;
            break;
        }
    }
    update();
    emit viewChanged();
}

QPointF MapView::toScreen(double wx, double wy) const
{
    const double scale = 256.0 * (1 << m_zoom);
    return QPointF(width() / 2 + (wx - m_cx) * scale, height() / 2 + (wy - m_cy) * scale);
}

void MapView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainter *p = &painter;
    p->fillRect(rect(), QColor(0xe5, 0xe7, 0xeb));
    const double scale = 256.0 * (1 << m_zoom);
    // Tiles: one zoom deeper on a sharp screen, so the map stays crisp.
    const qreal dpr = window() ? devicePixelRatioF() : 1.0;
    const int tz = std::min(19, m_zoom + (dpr >= 1.5 ? 1 : 0));
    const double tileSize = 256.0 / (1 << (tz - m_zoom));
    const double left = m_cx * scale - width() / 2, top = m_cy * scale - height() / 2;
    const int x0 = int(std::floor(left / tileSize)), y0 = int(std::floor(top / tileSize));
    const int x1 = int(std::floor((left + width()) / tileSize)), y1 = int(std::floor((top + height()) / tileSize));
    p->setRenderHint(QPainter::SmoothPixmapTransform);
    for (int ty = y0; ty <= y1; ++ty)
        for (int tx = x0; tx <= x1; ++tx) {
            const QRectF r(tx * tileSize - left, ty * tileSize - top, tileSize, tileSize);
            const QImage img = Tiles::instance()->image(Tiles::Map, tz, tx, ty);
            if (!img.isNull()) {
                p->drawImage(r, img);
            } else { // a grid while it comes (or offline)
                p->setPen(QColor(0xd1, 0xd5, 0xdb));
                p->drawRect(r);
            }
        }
    if (m_world.size() < 2)
        return;
    // The track: a dark casing, then the color by value.
    QPainterPath path(toScreen(m_world[0].x(), m_world[0].y()));
    for (int i = 1; i < m_world.size(); ++i)
        path.lineTo(toScreen(m_world[i].x(), m_world[i].y()));
    p->setPen(QPen(QColor(0, 0, 0, 120), 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->drawPath(path);
    const bool byValue = m_colored && m_hi > m_lo;
    if (!byValue) {
        p->setPen(QPen(QColor(0xf9, 0x73, 0x16), 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPath(path);
    } else {
        for (int i = 1; i < m_world.size(); ++i) {
            const double v = m_values[i];
            p->setPen(QPen(ramp((v - m_lo) / (m_hi - m_lo)), 4.5, Qt::SolidLine, Qt::RoundCap));
            p->drawLine(toScreen(m_world[i - 1].x(), m_world[i - 1].y()), toScreen(m_world[i].x(), m_world[i].y()));
        }
    }
    auto dot = [p](QPointF at, QColor c, double r) {
        p->setPen(QPen(Qt::white, 2.5));
        p->setBrush(c);
        p->drawEllipse(at, r, r);
    };
    dot(toScreen(m_world.last().x(), m_world.last().y()), QColor(0xdc, 0x26, 0x26), 6);
    dot(toScreen(m_world.first().x(), m_world.first().y()), QColor(0x16, 0xa3, 0x4a), 6);
    if (m_marker >= 0 && m_marker < m_world.size())
        dot(toScreen(m_world[m_marker].x(), m_world[m_marker].y()), QColor(0x11, 0x18, 0x27), 8);
}

void MapView::zoomAround(int z, QPointF at)
{
    z = std::clamp(z, 2, 18);
    if (z == m_zoom)
        return;
    // Keep the point under `at` where it is.
    const double s0 = 256.0 * (1 << m_zoom), s1 = 256.0 * (1 << z);
    const double wx = m_cx + (at.x() - width() / 2) / s0, wy = m_cy + (at.y() - height() / 2) / s0;
    m_cx = wx - (at.x() - width() / 2) / s1;
    m_cy = wy - (at.y() - height() / 2) / s1;
    m_zoom = z;
    m_fitted = false;
    update();
    emit viewChanged();
}

void MapView::zoomBy(int steps) { zoomAround(m_zoom + steps, QPointF(width() / 2, height() / 2)); }

void MapView::mousePressEvent(QMouseEvent *e) { m_last = e->position(); }

void MapView::mouseMoveEvent(QMouseEvent *e)
{
    const double scale = 256.0 * (1 << m_zoom);
    m_cx -= (e->position().x() - m_last.x()) / scale;
    m_cy -= (e->position().y() - m_last.y()) / scale;
    m_last = e->position();
    m_fitted = false;
    update();
}

void MapView::mouseDoubleClickEvent(QMouseEvent *e) { zoomAround(m_zoom + 1, e->position()); }

void MapView::wheelEvent(QWheelEvent *e)
{
    // A notch is 120; trackpads send many small ones.
    m_wheel += e->angleDelta().y();
    if (std::abs(m_wheel) >= 120) {
        zoomAround(m_zoom + (m_wheel > 0 ? 1 : -1), e->position());
        m_wheel = 0;
    }
}

bool MapView::event(QEvent *event)
{
    if (event->type() == QEvent::TouchBegin || event->type() == QEvent::TouchUpdate || event->type() == QEvent::TouchEnd) {
        touch(static_cast<QTouchEvent *>(event));
        return true;
    }
    return QWidget::event(event);
}

void MapView::touch(QTouchEvent *e)
{
    const auto &pts = e->points();
    if (pts.size() == 1) {
        const QPointF pos = pts.first().position();
        if (pts.first().state() == QEventPoint::Pressed) {
            m_last = pos;
        } else if (pts.first().state() == QEventPoint::Updated) {
            const double scale = 256.0 * (1 << m_zoom);
            m_cx -= (pos.x() - m_last.x()) / scale;
            m_cy -= (pos.y() - m_last.y()) / scale;
            m_last = pos;
            m_fitted = false;
            update();
        }
    } else if (pts.size() >= 2) {
        // Pinch: a zoom step each time the fingers' distance doubles or halves.
        const QPointF a = pts[0].position(), b = pts[1].position();
        const double d = std::hypot(a.x() - b.x(), a.y() - b.y());
        if (m_pinch <= 0 || pts[0].state() == QEventPoint::Pressed || pts[1].state() == QEventPoint::Pressed)
            m_pinch = d;
        else if (d > m_pinch * 1.7) {
            zoomAround(m_zoom + 1, (a + b) / 2);
            m_pinch = d;
        } else if (d < m_pinch / 1.7) {
            zoomAround(m_zoom - 1, (a + b) / 2);
            m_pinch = d;
        }
        m_last = pts[0].position();
    }
    if (e->type() == QEvent::TouchEnd)
        m_pinch = 0;
    e->accept();
}
