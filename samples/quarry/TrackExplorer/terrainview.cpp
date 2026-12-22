#include "terrainview.h"

#include "tiles.h"

#include <QPainter>
#include <QPainterPath>
#include <QVector3D>

#include <algorithm>
#include <cmath>
#include <QJSValue>

// A point from QML: a list, or a JS array that arrives as a QJSValue.
static QVariantList asList(const QVariant &v)
{
    if (v.metaType() == QMetaType::fromType<QJSValue>())
        return v.value<QJSValue>().toVariant().toList();
    return v.toList();
}

TerrainView::TerrainView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptTouchEvents(true);
    setAntialiasing(true);
    m_fly.setInterval(33);
    connect(&m_fly, &QTimer::timeout, this, [this] { m_yaw += 0.006; update(); });
    // Elevation tiles arrive later: rebuild with them.
    connect(Tiles::instance(), &Tiles::ready, this, [this] { if (!m_fromTiles && !m_track.isEmpty()) build(); });
}

void TerrainView::setTrack(const QVariantList &t)
{
    m_track = t;
    build();
    emit trackChanged();
}

// Local metres around the track's centre.
void TerrainView::build()
{
    m_path.clear();
    m_grid.clear();
    if (m_track.isEmpty())
        return;
    double s = 90, w = 180, n = -90, e = -180;
    for (const QVariant &v : m_track) {
        const QVariantList p = asList(v);
        s = std::min(s, p[0].toDouble()); n = std::max(n, p[0].toDouble());
        w = std::min(w, p[1].toDouble()); e = std::max(e, p[1].toDouble());
    }
    m_lat0 = (s + n) / 2;
    m_lon0 = (w + e) / 2;
    const double mLat = 111320, mLon = 111320 * std::cos(m_lat0 * M_PI / 180);
    m_half = std::max((n - s) * mLat, (e - w) * mLon) * 0.62 + 150;
    for (const QVariant &v : m_track) {
        const QVariantList p = asList(v);
        m_path << QVector3D(float((p[1].toDouble() - m_lon0) * mLon), float((p[0].toDouble() - m_lat0) * mLat), float(p[2].toDouble()));
    }

    // Heights from elevation tiles: the deepest zoom that needs at most 3×3 tiles.
    const double south = m_lat0 - m_half / mLat, north = m_lat0 + m_half / mLat;
    const double west = m_lon0 - m_half / mLon, east = m_lon0 + m_half / mLon;
    int z = 14;
    while (z > 3 && (int(Tiles::lonToX(east, z)) - int(Tiles::lonToX(west, z)) > 2 || int(Tiles::latToY(south, z)) - int(Tiles::latToY(north, z)) > 2))
        --z;
    bool complete = !Tiles::instance()->offline();
    QHash<qint64, QImage> tiles;
    for (int ty = int(Tiles::latToY(north, z)); ty <= int(Tiles::latToY(south, z)); ++ty)
        for (int tx = int(Tiles::lonToX(west, z)); tx <= int(Tiles::lonToX(east, z)); ++tx) {
            const QImage img = Tiles::instance()->image(Tiles::Elevation, z, tx, ty);
            if (img.isNull())
                complete = false;
            tiles.insert(qint64(tx) << 32 | ty, img);
        }
    m_fromTiles = complete;
    m_grid.resize(N * N);
    for (int j = 0; j < N; ++j)
        for (int i = 0; i < N; ++i) {
            const double x = -m_half + 2 * m_half * i / (N - 1), y = -m_half + 2 * m_half * j / (N - 1);
            double h;
            if (complete) {
                const double tx = Tiles::lonToX(m_lon0 + x / mLon, z), ty = Tiles::latToY(m_lat0 + y / mLat, z);
                const QImage &img = tiles[qint64(int(tx)) << 32 | int(ty)];
                h = Tiles::height(img, (tx - int(tx)) * img.width(), (ty - int(ty)) * img.height());
            } else {
                // From the track alone: heights weighted by nearness, sloping off away from it.
                double sum = 0, wsum = 0, nearest = 1e18;
                for (int k = 0; k < m_path.size(); k += std::max<qsizetype>(1, m_path.size() / 300)) {
                    const double d2 = std::pow(m_path[k].x() - x, 2) + std::pow(m_path[k].y() - y, 2);
                    const double wgt = 1 / (d2 + 2500);
                    sum += m_path[k].z() * wgt;
                    wsum += wgt;
                    nearest = std::min(nearest, d2);
                }
                h = sum / wsum - std::sqrt(nearest) * 0.05;
            }
            m_grid[j * N + i] = h;
        }
    const auto [lo, hi] = std::minmax_element(m_grid.begin(), m_grid.end());
    m_hmin = *lo;
    m_hmax = std::max(*hi, *lo + 1);
    update();
    emit changed();
}

QPointF TerrainView::project(double x, double y, double z, double *depth) const
{
    // Turn about the vertical, then tilt towards the viewer.
    const double c = std::cos(m_yaw), s = std::sin(m_yaw);
    const double rx = x * c - y * s, ry = x * s + y * c;
    const double cp = std::cos(m_pitch), sp = std::sin(m_pitch);
    const double up = ry * cp + z * sp;      // screen y (up)
    const double toward = -ry * sp + z * cp; // towards the viewer
    const double scale = std::min(width(), height()) / (2.3 * m_half) * m_zoom;
    const double persp = 1 / (1 - toward / (m_half * 6));
    if (depth)
        *depth = toward;
    return QPointF(width() / 2 + rx * scale * persp, height() * 0.55 - up * scale * persp);
}

void TerrainView::paint(QPainter *p)
{
    QLinearGradient sky(0, 0, 0, height());
    sky.setColorAt(0, QColor(0x0b, 0x12, 0x20));
    sky.setColorAt(1, QColor(0x1e, 0x29, 0x3b));
    p->fillRect(boundingRect(), sky);
    if (m_grid.size() != N * N)
        return;
    const double zs = m_exaggeration;
    auto zOf = [&](double h) { return (h - m_hmin) * zs; };
    auto X = [&](int i) { return -m_half + 2 * m_half * i / (N - 1); };

    // Each cell: its corners on screen, depth and shade; far ones first.
    struct Cell { QPointF q[4]; double depth; QColor colour; };
    QList<Cell> cells;
    cells.reserve((N - 1) * (N - 1));
    const QVector3D light = QVector3D(-0.5f, 0.6f, 0.8f).normalized();
    const double cell = 2 * m_half / (N - 1);
    for (int j = 0; j < N - 1; ++j)
        for (int i = 0; i < N - 1; ++i) {
            const double h00 = m_grid[j * N + i], h10 = m_grid[j * N + i + 1], h01 = m_grid[(j + 1) * N + i], h11 = m_grid[(j + 1) * N + i + 1];
            Cell c;
            double d0, d1, d2, d3;
            c.q[0] = project(X(i), X(j), zOf(h00), &d0);
            c.q[1] = project(X(i + 1), X(j), zOf(h10), &d1);
            c.q[2] = project(X(i + 1), X(j + 1), zOf(h11), &d2);
            c.q[3] = project(X(i), X(j + 1), zOf(h01), &d3);
            c.depth = d0 + d1 + d2 + d3;
            const QVector3D normal = QVector3D(float(-(h10 - h00 + h11 - h01) / 2 * zs), float(-(h01 - h00 + h11 - h10) / 2 * zs), float(cell)).normalized();
            const double shade = 0.45 + 0.55 * std::max(0.0f, QVector3D::dotProduct(normal, light));
            // Green valleys, brown slopes, pale tops.
            const double f = ((h00 + h11) / 2 - m_hmin) / (m_hmax - m_hmin);
            QColor base = f < 0.5 ? QColor::fromRgbF(0.30 + f * 0.5, 0.52 + f * 0.1, 0.30) : QColor::fromRgbF(0.55 + (f - 0.5) * 0.7, 0.50 + (f - 0.5) * 0.7, 0.42 + (f - 0.5) * 0.9);
            c.colour = QColor::fromRgbF(std::min(1.0, base.redF() * shade), std::min(1.0, base.greenF() * shade), std::min(1.0, base.blueF() * shade));
            cells << c;
        }
    std::sort(cells.begin(), cells.end(), [](const Cell &a, const Cell &b) { return a.depth < b.depth; });
    p->setRenderHint(QPainter::Antialiasing, false);
    for (const Cell &c : cells) {
        p->setPen(QPen(c.colour, 1));
        p->setBrush(c.colour);
        p->drawPolygon(c.q, 4);
    }
    p->setRenderHint(QPainter::Antialiasing, true);

    // The track, a little above the ground.
    if (m_path.size() > 1) {
        QPainterPath path;
        for (int k = 0; k < m_path.size(); ++k) {
            const QPointF at = project(m_path[k].x(), m_path[k].y(), zOf(m_path[k].z()) + 6 * zs);
            k ? path.lineTo(at) : path.moveTo(at);
        }
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(QColor(0, 0, 0, 140), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPath(path);
        p->setPen(QPen(QColor(0xf9, 0x73, 0x16), 3.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPath(path);
        if (m_cursor >= 0 && m_cursor < m_path.size()) {
            const QPointF at = project(m_path[m_cursor].x(), m_path[m_cursor].y(), zOf(m_path[m_cursor].z()) + 6 * zs);
            p->setPen(QPen(Qt::white, 2.5));
            p->setBrush(QColor(0x11, 0x18, 0x27));
            p->drawEllipse(at, 7, 7);
        }
    }
}

void TerrainView::mousePressEvent(QMouseEvent *e) { m_last = e->position(); setFlying(false); }

void TerrainView::mouseMoveEvent(QMouseEvent *e)
{
    m_yaw += (e->position().x() - m_last.x()) * 0.01;
    m_pitch = std::clamp(m_pitch + (e->position().y() - m_last.y()) * 0.005, 0.15, 1.45);
    m_last = e->position();
    update();
}

void TerrainView::wheelEvent(QWheelEvent *e)
{
    m_zoom = std::clamp(m_zoom * std::pow(1.0015, e->angleDelta().y()), 0.5, 4.0);
    update();
}

void TerrainView::touchEvent(QTouchEvent *e)
{
    const auto &pts = e->points();
    if (pts.size() == 1) {
        const QPointF pos = pts.first().position();
        if (pts.first().state() == QEventPoint::Pressed) {
            m_last = pos;
            setFlying(false);
        } else {
            m_yaw += (pos.x() - m_last.x()) * 0.01;
            m_pitch = std::clamp(m_pitch + (pos.y() - m_last.y()) * 0.005, 0.15, 1.45);
            m_last = pos;
            update();
        }
    } else if (pts.size() >= 2) {
        const double d = std::hypot(pts[0].position().x() - pts[1].position().x(), pts[0].position().y() - pts[1].position().y());
        if (m_pinch > 0)
            m_zoom = std::clamp(m_zoom * d / m_pinch, 0.5, 4.0);
        m_pinch = d;
        m_last = pts[0].position();
        update();
    }
    if (e->type() == QEvent::TouchEnd)
        m_pinch = 0;
    e->accept();
}
