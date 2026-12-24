// The ground around the track in 3D, for Qt Quick: drag to turn, pinch or scroll to zoom, fly
// around, exaggerate the heights. terrain.cpp makes it, scene.cpp draws it.
#pragma once

#include "sceneview.h"
#include "terrain.h"

#include <QTimer>

class TerrainView : public SceneView
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList track READ track WRITE setTrack NOTIFY trackChanged) // [[lat, lon, height]]
    Q_PROPERTY(double exaggeration READ exaggeration WRITE setExaggeration NOTIFY changed)
    Q_PROPERTY(bool flying READ flying WRITE setFlying NOTIFY changed)
    Q_PROPERTY(bool fromTiles READ fromTiles NOTIFY changed)
    Q_PROPERTY(int cursor READ cursor WRITE setCursor NOTIFY changed)

public:
    explicit TerrainView(QQuickItem *parent = nullptr);
    QVariantList track() const { return m_track; }
    void setTrack(const QVariantList &track);
    double exaggeration() const { return m_terrain.exaggeration(); }
    void setExaggeration(double times) { m_terrain.setExaggeration(times); }
    bool flying() const { return m_fly.isActive(); }
    void setFlying(bool flying);
    bool fromTiles() const { return m_terrain.fromTiles(); }
    int cursor() const { return m_terrain.marker(); }
    void setCursor(int point) { m_terrain.setMarker(point); }

signals:
    void trackChanged();
    void changed();

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    QVariantList m_track;
    Terrain m_terrain;
    QTimer m_fly;
};
