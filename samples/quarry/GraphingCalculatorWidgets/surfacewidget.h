// The 3D surface as a widget, drawn by the graphics chip (QRhiWidget). Drag to turn,
// right-drag or Shift-drag to slide, scroll or pinch to zoom, double-click to reset.
// In mainwindow.ui it's a QWidget promoted to SurfaceWidget; surface.cpp does the work.
#pragma once

#include "surface.h"

#include <QRhiWidget>

class QLabel;
class QTimer;

class SurfaceWidget : public QRhiWidget
{
    Q_OBJECT

public:
    explicit SurfaceWidget(QWidget *parent = nullptr);
    bool setFunction(const QString &text); // false: it doesn't parse
    void resetView();

protected:
    void initialize(QRhiCommandBuffer *cb) override;
    void render(QRhiCommandBuffer *cb) override;
    void releaseResources() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;

private:
    void cameraMoved();
    void placeLabels();

    SurfaceGeometry m_geometry;
    SurfaceCamera m_camera;
    std::unique_ptr<SurfacePainter> m_painter;
    QPointF m_last;
    bool m_sliding = false, m_pinching = false;
    QTimer *m_still; // fires when the camera has stopped
    QLabel *m_info;
    QList<QLabel *> m_axes; // x, y, z
};
