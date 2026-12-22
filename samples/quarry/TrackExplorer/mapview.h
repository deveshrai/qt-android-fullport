// The map: OpenStreetMap tiles with the track on them, coloured by a value along it (speed,
// heart rate, height) or plain, and a cursor point. Drag to move, pinch, scroll or
// double-click to zoom; fit() shows the whole track. Sharp screens get tiles a zoom deeper.
#pragma once
#include <QQuickPaintedItem>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class MapView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList track READ track WRITE setTrack NOTIFY trackChanged) // [[lat, lon, value], …]
    Q_PROPERTY(int cursor READ cursor WRITE setCursor NOTIFY cursorChanged)      // an index, or -1
    Q_PROPERTY(bool coloured READ coloured WRITE setColoured NOTIFY trackChanged)
    Q_PROPERTY(int zoom READ zoom NOTIFY viewChanged)
public:
    explicit MapView(QQuickItem *parent = nullptr);
    QVariantList track() const { return m_track; }
    void setTrack(const QVariantList &t);
    int cursor() const { return m_cursor; }
    void setCursor(int c);
    bool coloured() const { return m_coloured; }
    void setColoured(bool c) { m_coloured = c; update(); }
    int zoom() const { return m_zoom; }
    Q_INVOKABLE void fit();
    Q_INVOKABLE void zoomBy(int steps);
    void paint(QPainter *p) override;

signals:
    void trackChanged();
    void cursorChanged();
    void viewChanged();

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *) override {}
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void touchEvent(QTouchEvent *e) override;
    void geometryChange(const QRectF &n, const QRectF &o) override;

private:
    void zoomAround(int z, QPointF at);
    QPointF toScreen(double lat, double lon) const;
    QVariantList m_track;
    QList<QPointF> m_world; // the track at zoom 0, in tile units
    QList<double> m_values;
    double m_lo = 0, m_hi = 1;
    int m_cursor = -1, m_zoom = 3;
    double m_cx = 0.5, m_cy = 0.5; // the centre at zoom 0
    bool m_coloured = true, m_fitted = false;
    QPointF m_last;
    double m_pinch = 0;
    int m_wheel = 0;
};

QColor ramp(double f); // blue → green → yellow → red
