#include "terrainview.h"

#include <QJSValue>

TerrainView::TerrainView(QQuickItem *parent)
    : SceneView(parent)
{
    lookFrom(-35, 35);
    connect(&m_terrain, &Terrain::changed, this, [this] {
        setScene(m_terrain.scene());
        emit changed();
    });
    m_fly.setInterval(16);
    connect(&m_fly, &QTimer::timeout, this, [this] { turnBy(-0.4, 0); });
}

void TerrainView::setTrack(const QVariantList &track)
{
    m_track = track;
    QVariantList points; // from QML they may be JavaScript arrays
    for (const QVariant &p : track)
        points << (p.metaType() == QMetaType::fromType<QJSValue>() ? QVariant(p.value<QJSValue>().toVariant().toList()) : p);
    m_terrain.setTrack(points);
    emit trackChanged();
}

void TerrainView::setFlying(bool flying)
{
    if (flying)
        m_fly.start();
    else
        m_fly.stop();
    emit changed();
}

void TerrainView::mousePressEvent(QMouseEvent *event)
{
    setFlying(false);
    SceneView::mousePressEvent(event);
}
