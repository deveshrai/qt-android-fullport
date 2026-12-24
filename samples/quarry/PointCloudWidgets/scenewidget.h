// A Scene as a widget (QRhiWidget). Drag to turn, right-drag or Shift-drag to slide, scroll or
// pinch to zoom, double-click to see it all. In a form it's a QWidget promoted to SceneWidget;
// scene.cpp draws it.
#pragma once

#include "scene.h"

#include <QRhiWidget>

class QTimer;

class SceneWidget : public QRhiWidget
{
    Q_OBJECT

public:
    explicit SceneWidget(QWidget *parent = nullptr);
    void setScene(std::shared_ptr<const Scene> scene); // fits it when it has another size
    void setBackground(const QColor &color) { m_background = color; update(); }
    void fit();
    void lookFrom(double yawDegrees, double pitchDegrees); // and fit
    void turnBy(double dx, double dy);                     // in pixels, as a drag

signals:
    void touched(); // by hand: a button's own turning should stop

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
    void moved();
    std::shared_ptr<const Scene> m_scene;
    SceneCamera m_camera;
    std::unique_ptr<ScenePainter> m_painter;
    QColor m_background = Qt::black;
    QPointF m_last;
    bool m_sliding = false, m_pinching = false, m_fitted = true; // until it's moved by hand, it's fitted again as the widget gets its size
    QTimer *m_still; // fires when the camera has stopped
};
