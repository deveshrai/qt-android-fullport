// The map: OpenStreetMap tiles with the track on them, colored by a value along it (speed,
// heart rate, height) or plain, and a cursor point. Drag to move, pinch, scroll or
// double-click to zoom; fit() shows the whole track. Sharp screens get tiles a zoom deeper.
#pragma once
#include <QWidget>
#include <QVariantList>

class QTouchEvent;

class MapView : public QWidget
{
    Q_OBJECT
public:
    explicit MapView(QWidget *parent = nullptr);
    QVariantList track() const { return m_track; }
    void setTrack(const QVariantList &t);
    int marker() const { return m_marker; } // the point of the track that's marked; -1 none
    void setMarker(int c);
    bool colored() const { return m_colored; }
    void setColored(bool c) { m_colored = c; update(); }
    int zoom() const { return m_zoom; }
    void fit();
    void zoomBy(int steps);
    void paintEvent(QPaintEvent *event) override;

signals:
    void trackChanged();
    void markerChanged();
    void viewChanged();

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *) override {}
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    bool event(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void touch(QTouchEvent *e);
    void zoomAround(int z, QPointF at);
    QPointF toScreen(double lat, double lon) const;
    QVariantList m_track;
    QList<QPointF> m_world; // the track at zoom 0, in tile units
    QList<double> m_values;
    double m_lo = 0, m_hi = 1;
    int m_marker = -1, m_zoom = 3;
    double m_cx = 0.5, m_cy = 0.5; // the centre at zoom 0
    bool m_colored = true, m_fitted = true;
    QPointF m_last;
    double m_pinch = 0;
    int m_wheel = 0;
};

QColor ramp(double f); // blue → green → yellow → red
