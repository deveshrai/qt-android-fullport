// The ground around a track as a Scene: heights from elevation tiles (offline, estimated from
// the track's own), with the track lying on it. The Qt Quick and the Qt Widgets version share it.
#pragma once

#include "scene.h"

#include <QObject>
#include <QVariantList>

class Terrain : public QObject
{
    Q_OBJECT

public:
    explicit Terrain(QObject *parent = nullptr);
    void setTrack(const QVariantList &track); // [[lat, lon, height in meters]]
    void setExaggeration(double times);       // of the heights
    double exaggeration() const { return m_exaggeration; }
    void setMarker(int point);                // a ball at this point of the track; -1 none
    int marker() const { return m_marker; }
    bool fromTiles() const { return m_fromTiles; }
    std::shared_ptr<const Scene> scene() const { return m_scene; } // null without a track

signals:
    void changed(); // another scene

private:
    void findHeights();
    void build();
    static constexpr int N = 161;  // heights along each side
    QVariantList m_track;
    QList<QVector3D> m_path;       // in meters from the middle: x east, y north, z up
    QList<double> m_heights;       // N × N, from the southwest
    double m_lat = 0, m_lon = 0;   // the middle
    double m_half = 1000;          // half a side, in meters
    double m_low = 0, m_high = 1;
    double m_exaggeration = 1.5;
    int m_marker = -1;
    bool m_fromTiles = false;
    std::shared_ptr<const Scene> m_scene;
};
