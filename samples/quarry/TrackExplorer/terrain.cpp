#include "terrain.h"

#include "tiles.h"

#include <QHash>

#include <algorithm>
#include <cmath>

Terrain::Terrain(QObject *parent)
    : QObject(parent)
{
    connect(Tiles::instance(), &Tiles::ready, this, [this] { // elevation tiles arrive later
        if (m_fromTiles || m_path.isEmpty())
            return;
        findHeights();
        if (m_fromTiles)
            build();
    });
}

void Terrain::setTrack(const QVariantList &track)
{
    if (track == m_track && !track.isEmpty())
        return;
    m_track = track;
    m_path.clear();
    if (track.isEmpty()) {
        m_scene.reset();
        emit changed();
        return;
    }
    double south = 90, west = 180, north = -90, east = -180;
    for (const QVariant &v : track) {
        const QVariantList p = v.toList();
        south = std::min(south, p.at(0).toDouble());
        north = std::max(north, p.at(0).toDouble());
        west = std::min(west, p.at(1).toDouble());
        east = std::max(east, p.at(1).toDouble());
    }
    m_lat = (south + north) / 2;
    m_lon = (west + east) / 2;
    const double perLat = 111320, perLon = 111320 * std::cos(m_lat * M_PI / 180);
    m_half = std::max((north - south) * perLat, (east - west) * perLon) * 0.62 + 150;
    for (const QVariant &v : track) {
        const QVariantList p = v.toList();
        m_path << QVector3D(float((p.at(1).toDouble() - m_lon) * perLon), float((p.at(0).toDouble() - m_lat) * perLat), p.at(2).toFloat());
    }
    findHeights();
    build();
}

void Terrain::setExaggeration(double times)
{
    m_exaggeration = times;
    build();
}

void Terrain::setMarker(int point)
{
    if (point == m_marker)
        return;
    m_marker = point;
    build();
}

void Terrain::findHeights()
{
    const double perLat = 111320, perLon = 111320 * std::cos(m_lat * M_PI / 180);
    const double south = m_lat - m_half / perLat, north = m_lat + m_half / perLat, west = m_lon - m_half / perLon, east = m_lon + m_half / perLon;
    // The deepest zoom that needs at most 3 × 3 tiles.
    int z = 14;
    while (z > 3 && (int(Tiles::lonToX(east, z)) - int(Tiles::lonToX(west, z)) > 2 || int(Tiles::latToY(south, z)) - int(Tiles::latToY(north, z)) > 2))
        --z;
    m_fromTiles = !Tiles::instance()->offline();
    QHash<qint64, QImage> tiles;
    for (int ty = int(Tiles::latToY(north, z)); ty <= int(Tiles::latToY(south, z)); ++ty)
        for (int tx = int(Tiles::lonToX(west, z)); tx <= int(Tiles::lonToX(east, z)); ++tx) {
            const QImage image = Tiles::instance()->image(Tiles::Elevation, z, tx, ty);
            m_fromTiles = m_fromTiles && !image.isNull();
            tiles.insert(qint64(tx) << 32 | ty, image);
        }
    m_heights.resize(N * N);
    const qsizetype step = std::max<qsizetype>(1, m_path.size() / 150);
    for (int j = 0; j < N; ++j)
        for (int i = 0; i < N; ++i) {
            const double x = -m_half + 2 * m_half * i / (N - 1), y = -m_half + 2 * m_half * j / (N - 1);
            if (m_fromTiles) {
                const double tx = Tiles::lonToX(m_lon + x / perLon, z), ty = Tiles::latToY(m_lat + y / perLat, z);
                const QImage &image = tiles[qint64(int(tx)) << 32 | int(ty)];
                m_heights[j * N + i] = Tiles::height(image, (tx - int(tx)) * image.width(), (ty - int(ty)) * image.height());
                continue;
            }
            // From the track alone: its heights weighted by nearness, sloping off away from it.
            double sum = 0, weights = 0, nearest = 1e18;
            for (qsizetype k = 0; k < m_path.size(); k += step) {
                const double dx = m_path.at(k).x() - x, dy = m_path.at(k).y() - y, d2 = dx * dx + dy * dy, w = 1 / (d2 + 2500);
                sum += m_path.at(k).z() * w;
                weights += w;
                nearest = std::min(nearest, d2);
            }
            m_heights[j * N + i] = sum / weights - std::sqrt(nearest) * 0.05;
        }
    const auto [low, high] = std::minmax_element(m_heights.cbegin(), m_heights.cend());
    m_low = *low;
    m_high = std::max(*high, *low + 1);
}

// Green valleys, brown slopes, pale tops.
static float groundColor(double f)
{
    if (f < 0.5)
        return Scene::color(int(255 * (0.30 + f * 0.5)), int(255 * (0.52 + f * 0.1)), int(255 * 0.30));
    f -= 0.5;
    return Scene::color(int(255 * (0.55 + f * 0.7)), int(255 * (0.50 + f * 0.7)), int(255 * (0.42 + f * 0.9)));
}

void Terrain::build()
{
    if (m_path.isEmpty())
        return;
    static int revision = 0;
    auto scene = std::make_shared<Scene>();
    scene->revision = ++revision;
    // The ground is 2 × 2 units, whatever its size.
    const float unit = float(1 / m_half), up = float(m_exaggeration / m_half);
    auto height = [&](int i, int j) { return float(m_heights.at(j * N + i) - m_low) * up; };
    const float step = 2.0f / (N - 1);
    for (int j = 0; j < N; ++j)
        for (int i = 0; i < N; ++i) {
            const int i0 = std::max(i - 1, 0), i1 = std::min(i + 1, N - 1), j0 = std::max(j - 1, 0), j1 = std::min(j + 1, N - 1);
            const QVector3D normal(-(height(i1, j) - height(i0, j)) / (step * (i1 - i0)), -(height(i, j1) - height(i, j0)) / (step * (j1 - j0)), 1);
            scene->addVertex(scene->mesh, {-1 + step * i, -1 + step * j, height(i, j)}, normal.normalized(),
                             groundColor((m_heights.at(j * N + i) - m_low) / (m_high - m_low)));
        }
    for (quint32 j = 0; j < N - 1; ++j)
        for (quint32 i = 0; i < N - 1; ++i) {
            const quint32 a = j * N + i;
            scene->triangles.insert(scene->triangles.end(), {a, a + 1, a + N + 1, a, a + N + 1, a + N});
        }

    // The track: a tube, lying on the ground.
    auto place = [&](const QVector3D &p) { // on the ground here, or a little over it where the track says so
        const float x = p.x() * unit, y = p.y() * unit;
        const float gx = std::clamp((x + 1) / step, 0.0f, float(N - 1) - 0.001f), gy = std::clamp((y + 1) / step, 0.0f, float(N - 1) - 0.001f);
        const int i = int(gx), j = int(gy);
        const float fx = gx - i, fy = gy - j;
        const float ground = (height(i, j) * (1 - fx) + height(i + 1, j) * fx) * (1 - fy) + (height(i, j + 1) * (1 - fx) + height(i + 1, j + 1) * fx) * fy;
        return QVector3D(x, y, std::max(ground, float(p.z() - m_low) * up) + 0.006f);
    };
    constexpr int sides = 8;
    const float radius = 0.008f, orange = Scene::color(0xf9, 0x73, 0x16);
    QList<QVector3D> line;
    for (const QVector3D &p : std::as_const(m_path))
        if (const QVector3D at = place(p); line.isEmpty() || (at - line.last()).length() > 0.006f)
            line << at;
    const quint32 first = quint32(scene->mesh.size() / 7);
    for (qsizetype k = 0; k < line.size(); ++k) {
        const QVector3D along = (line.at(std::min(k + 1, line.size() - 1)) - line.at(std::max<qsizetype>(k - 1, 0))).normalized();
        const QVector3D side = QVector3D::crossProduct(along, {0, 0, 1}).normalized(), over = QVector3D::crossProduct(side, along);
        for (int s = 0; s < sides; ++s) {
            const float angle = float(2 * M_PI * s / sides);
            const QVector3D normal = side * std::cos(angle) + over * std::sin(angle);
            scene->addVertex(scene->mesh, line.at(k) + normal * radius, normal, orange);
            if (k + 1 < line.size()) {
                const quint32 a = first + quint32(k) * sides + s, b = first + quint32(k) * sides + (s + 1) % sides;
                scene->triangles.insert(scene->triangles.end(), {a, b, b + sides, a, b + sides, a + sides});
            }
        }
    }
    if (m_marker >= 0 && m_marker < m_path.size()) {
        const QVector3D at = place(m_path.at(m_marker));
        scene->points = {at.x(), at.y(), at.z() + 0.015f, Scene::color(255, 255, 255)};
        scene->radius = 0.028f;
    }
    scene->shine = 0.04f;
    scene->low = {-0.8f, -0.8f, 0}; // closer than all of it: the corners may go off the view
    scene->high = {0.8f, 0.8f, std::max(0.2f, float(m_high - m_low) * up)};
    m_scene = scene;
    emit changed();
}
