// The ground around the track in 3D, from elevation tiles, with the track on it. Drag to turn,
// pinch or scroll to zoom, fly around, exaggerate heights up to three times. Offline, the
// ground is estimated from the track's own heights. Drawn with QPainter: a shaded grid, far
// side first.
#pragma once
#include <QQuickPaintedItem>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class TerrainView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList track READ track WRITE setTrack NOTIFY trackChanged) // [[lat, lon, ele], …]
    Q_PROPERTY(double exaggeration READ exaggeration WRITE setExaggeration NOTIFY changed)
    Q_PROPERTY(bool flying READ flying WRITE setFlying NOTIFY changed)
    Q_PROPERTY(bool fromTiles READ fromTiles NOTIFY changed) // where the heights came from
    Q_PROPERTY(int cursor READ cursor WRITE setCursor NOTIFY changed)
public:
    explicit TerrainView(QQuickItem *parent = nullptr);
    QVariantList track() const { return m_track; }
    void setTrack(const QVariantList &t);
    double exaggeration() const { return m_exaggeration; }
    void setExaggeration(double e) { m_exaggeration = e; update(); emit changed(); }
    bool flying() const { return m_fly.isActive(); }
    void setFlying(bool f) { f ? m_fly.start() : m_fly.stop(); emit changed(); }
    bool fromTiles() const { return m_fromTiles; }
    int cursor() const { return m_cursor; }
    void setCursor(int c) { m_cursor = c; update(); }
    void paint(QPainter *p) override;

signals:
    void trackChanged();
    void changed();

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *) override {}
    void wheelEvent(QWheelEvent *e) override;
    void touchEvent(QTouchEvent *e) override;

private:
    void build();
    QPointF project(double x, double y, double z, double *depth = nullptr) const;
    QVariantList m_track;
    QList<QVector3D> m_path;        // the track in local metres (x east, y north, z up)
    QList<double> m_grid;           // N×N heights
    static constexpr int N = 56;
    double m_half = 1000;           // half the grid's side, metres
    double m_hmin = 0, m_hmax = 1;
    double m_yaw = 0.6, m_pitch = 0.75, m_zoom = 1, m_exaggeration = 1.5;
    bool m_fromTiles = false;
    int m_cursor = -1;
    QTimer m_fly;
    QPointF m_last;
    double m_pinch = 0;
    double m_lat0 = 0, m_lon0 = 0;
};
